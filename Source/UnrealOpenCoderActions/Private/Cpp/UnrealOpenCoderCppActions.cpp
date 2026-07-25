// Copyright UnrealOpenCoder. All Rights Reserved.

#include "Cpp/UnrealOpenCoderCppActions.h"
#include "UnrealOpenCoderCoreModule.h"
#include "UnrealOpenCoderSettings.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformFileManager.h"
#include "DesktopPlatformModule.h"
#include "Interfaces/IMainFrameModule.h"


FUnrealOpenCoderCppActions::FUnrealOpenCoderCppActions() {}
FUnrealOpenCoderCppActions::~FUnrealOpenCoderCppActions() {}

FName FUnrealOpenCoderCppActions::GetActionName() const { return FName(TEXT("Cpp")); }
FText FUnrealOpenCoderCppActions::GetDisplayName() const { return FText::FromString(TEXT("C++ Generation Actions")); }
EUnrealOpenCoderActionCategory FUnrealOpenCoderCppActions::GetCategory() const { return EUnrealOpenCoderActionCategory::Cpp; }
EUnrealOpenCoderRiskLevel FUnrealOpenCoderCppActions::GetDefaultRiskLevel() const { return EUnrealOpenCoderRiskLevel::High; }
bool FUnrealOpenCoderCppActions::CanUndo() const { return false; }
bool FUnrealOpenCoderCppActions::UndoAction() { return false; }

TArray<FString> FUnrealOpenCoderCppActions::GetSupportedToolNames() const
{
	return {
		TEXT("create_cpp_class"),
		TEXT("modify_cpp_file"),
		TEXT("trigger_compile"),
		TEXT("regenerate_project_files")
	};
}

bool FUnrealOpenCoderCppActions::ValidateParams(const TSharedRef<FJsonObject>& Params, TArray<FString>& OutErrors) const
{
	// For code gen, validate that the code doesn't contain dangerous patterns
	FString HeaderCode, CppCode;
	if (Params->TryGetStringField(TEXT("header_code"), HeaderCode))
	{
		TArray<FString> Violations;
		if (!ValidateCodeSafety(HeaderCode, Violations))
		{
			for (const FString& V : Violations) OutErrors.Add(FString::Printf(TEXT("Header: %s"), *V));
			return false;
		}
	}
	if (Params->TryGetStringField(TEXT("cpp_code"), CppCode))
	{
		TArray<FString> Violations;
		if (!ValidateCodeSafety(CppCode, Violations))
		{
			for (const FString& V : Violations) OutErrors.Add(FString::Printf(TEXT("Cpp: %s"), *V));
			return false;
		}
	}
	return true;
}

FUnrealOpenCoderActionPlan FUnrealOpenCoderCppActions::PreviewAction(const TSharedRef<FJsonObject>& Params)
{
	FUnrealOpenCoderActionPlan Plan;
	Plan.Summary = TEXT("C++ code generation (HIGH RISK — requires compilation)");
	Plan.MaxRiskLevel = EUnrealOpenCoderRiskLevel::High;

	FUnrealOpenCoderAction Action;
	Action.Description = Plan.Summary;
	Action.Category = EUnrealOpenCoderActionCategory::Cpp;
	Action.RiskLevel = EUnrealOpenCoderRiskLevel::High;

	FString ClassName;
	if (Params->TryGetStringField(TEXT("class_name"), ClassName))
	{
		FString HeaderPath = FPaths::Combine(FPaths::GameSourceDir(), FApp::GetProjectName(), TEXT("Public"), ClassName + TEXT(".h"));
		FString CppPath = FPaths::Combine(FPaths::GameSourceDir(), FApp::GetProjectName(), TEXT("Private"), ClassName + TEXT(".cpp"));
		Action.AffectedPaths.Add(HeaderPath);
		Action.AffectedPaths.Add(CppPath);
	}

	Plan.Actions.Add(Action);
	return Plan;
}

FUnrealOpenCoderActionResult FUnrealOpenCoderCppActions::ExecuteAction(const TSharedRef<FJsonObject>& Params)
{
	FUnrealOpenCoderActionResult Result;
	Result.bSuccess = false;

	if (Params->HasField(TEXT("class_name")) && Params->HasField(TEXT("header_code")))
	{
		return ExecuteCreateCppClass(Params, Result);
	}
	else if (Params->HasField(TEXT("file_path")) && Params->HasField(TEXT("content")))
	{
		return ExecuteModifyCppFile(Params, Result);
	}
	else if (Params->HasField(TEXT("compile")) && Params->GetBoolField(TEXT("compile")))
	{
		return ExecuteTriggerCompile(Result);
	}
	else if (Params->HasField(TEXT("regenerate_project")))
	{
		return ExecuteRegenerateProjectFiles(Result);
	}

	Result.Errors.Add(TEXT("Could not determine C++ action from parameters."));
	return Result;
}

FUnrealOpenCoderActionResult FUnrealOpenCoderCppActions::ExecuteCreateCppClass(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result)
{
	FString ClassName = Params->GetStringField(TEXT("class_name"));
	FString HeaderCode = Params->GetStringField(TEXT("header_code"));
	FString CppCode;
	Params->TryGetStringField(TEXT("cpp_code"), CppCode);

	// Validate code safety
	TArray<FString> Violations;
	if (!ValidateCodeSafety(HeaderCode, Violations) || (!CppCode.IsEmpty() && !ValidateCodeSafety(CppCode, Violations)))
	{
		Result.Errors.Add(TEXT("Generated code failed safety validation:"));
		Result.Errors.Append(Violations);
		return Result;
	}

	// CRITICAL: Detect structural header changes that Live Coding CANNOT handle.
	// On Linux, reflected header changes require a full Unreal Build Tool compile and editor restart:
	// - New UCLASS / USTRUCT / UENUM macros in headers
	// - New UPROPERTY / UFUNCTION declarations
	// - Changes to the UObject reflection system
	// The binaries can be built while the editor is open, but the editor must restart before loading them.
	bool bHasStructuralHeaderChanges = false;
	if (HeaderCode.Contains(TEXT("UCLASS(")) ||
		HeaderCode.Contains(TEXT("USTRUCT(")) ||
		HeaderCode.Contains(TEXT("UENUM(")) ||
		HeaderCode.Contains(TEXT("GENERATED_BODY()")) ||
		HeaderCode.Contains(TEXT("GENERATED_UCLASS_BODY()")) ||
		HeaderCode.Contains(TEXT("GENERATED_USTRUCT_BODY()")))
	{
		bHasStructuralHeaderChanges = true;
		Result.Warnings.Add(TEXT("⚠ STRUCTURAL HEADER CHANGE DETECTED: This file contains UCLASS/USTRUCT/UENUM macros. "
			"Live Coding CANNOT compile these changes. You MUST close and restart the Unreal Editor, "
			"then compile from your IDE (Visual Studio / Rider) for these changes to take effect."));
	}

	// Determine target paths
	FString ModuleName = FApp::GetProjectName();
	FString PublicDir = FPaths::Combine(FPaths::GameSourceDir(), ModuleName, TEXT("Public"));
	FString PrivateDir = FPaths::Combine(FPaths::GameSourceDir(), ModuleName, TEXT("Private"));

	// Allow custom subdirectory
	FString SubDir;
	if (Params->TryGetStringField(TEXT("subdirectory"), SubDir))
	{
		PublicDir = FPaths::Combine(PublicDir, SubDir);
		PrivateDir = FPaths::Combine(PrivateDir, SubDir);
	}

	FString HeaderPath = FPaths::Combine(PublicDir, ClassName + TEXT(".h"));
	FString CppPath = FPaths::Combine(PrivateDir, ClassName + TEXT(".cpp"));

	// Ensure directories exist
	IFileManager::Get().MakeDirectory(*PublicDir, true);
	IFileManager::Get().MakeDirectory(*PrivateDir, true);

	// Write header
	if (!WriteFileWithBackup(HeaderPath, HeaderCode))
	{
		Result.Errors.Add(FString::Printf(TEXT("Failed to write header: %s"), *HeaderPath));
		return Result;
	}
	Result.ModifiedPaths.Add(HeaderPath);

	// Write cpp (if provided)
	if (!CppCode.IsEmpty())
	{
		if (!WriteFileWithBackup(CppPath, CppCode))
		{
			Result.Errors.Add(FString::Printf(TEXT("Failed to write cpp: %s"), *CppPath));
			return Result;
		}
		Result.ModifiedPaths.Add(CppPath);
	}

	UE_LOG(LogUnrealOpenCoder, Log, TEXT("CppActions: Created class %s at %s"), *ClassName, *HeaderPath);

	// Auto-trigger compilation if requested — but BLOCK if structural header changes detected
	bool bAutoCompile = false;
	Params->TryGetBoolField(TEXT("auto_compile"), bAutoCompile);
	if (bAutoCompile)
	{
		if (bHasStructuralHeaderChanges)
		{
			Result.Warnings.Add(TEXT("Auto-compile SKIPPED: Structural header changes (UCLASS/USTRUCT/UENUM) detected. "
				"Run the Linux Unreal Build Tool compile, then restart the editor."));
		}
		else
		{
			FUnrealOpenCoderActionResult CompileResult;
			ExecuteTriggerCompile(CompileResult);
			if (!CompileResult.bSuccess)
			{
				Result.Warnings.Add(TEXT("Code written but compilation failed. Check build output."));
				Result.Warnings.Append(CompileResult.Errors);
			}
		}
	}

	Result.bSuccess = true;
	Result.ResultMessage = FString::Printf(TEXT("Created C++ class '%s' (%s, %s)"),
		*ClassName, *HeaderPath, CppCode.IsEmpty() ? TEXT("header only") : *CppPath);
	return Result;
}

FUnrealOpenCoderActionResult FUnrealOpenCoderCppActions::ExecuteModifyCppFile(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result)
{
	FString FilePath = Params->GetStringField(TEXT("file_path"));
	FString Content = Params->GetStringField(TEXT("content"));

	// Validate the path is within project source
	if (!FilePath.StartsWith(FPaths::GameSourceDir()) && !FilePath.StartsWith(FPaths::ProjectDir()))
	{
		Result.Errors.Add(FString::Printf(TEXT("Path not allowed: %s (must be within project source)"), *FilePath));
		return Result;
	}

	// Validate code safety
	TArray<FString> Violations;
	if (!ValidateCodeSafety(Content, Violations))
	{
		Result.Errors.Add(TEXT("Code failed safety validation:"));
		Result.Errors.Append(Violations);
		return Result;
	}

	if (!WriteFileWithBackup(FilePath, Content))
	{
		Result.Errors.Add(FString::Printf(TEXT("Failed to write file: %s"), *FilePath));
		return Result;
	}

	Result.bSuccess = true;
	Result.ResultMessage = FString::Printf(TEXT("Modified file: %s"), *FilePath);
	Result.ModifiedPaths.Add(FilePath);
	return Result;
}

FUnrealOpenCoderActionResult FUnrealOpenCoderCppActions::ExecuteTriggerCompile(FUnrealOpenCoderActionResult& Result)
{
#if PLATFORM_LINUX
	const FString BuildScript = FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::EngineDir(), TEXT("Build/BatchFiles/Linux/Build.sh")));
	const FString ProjectPath = FPaths::ConvertRelativePathToFull(FPaths::GetProjectFilePath());
	const FString ProjectDirectory = FPaths::GetPath(ProjectPath);
	FString TargetName(FApp::GetProjectName());
	TargetName += TEXT("Editor");

	if (!IFileManager::Get().FileExists(*BuildScript))
	{
		Result.bSuccess = false;
		Result.Errors.Add(FString::Printf(
			TEXT("Linux Unreal Build Tool script was not found: %s"), *BuildScript));
		return Result;
	}

	if (ProjectPath.IsEmpty() || !IFileManager::Get().FileExists(*ProjectPath))
	{
		Result.bSuccess = false;
		Result.Errors.Add(FString::Printf(
			TEXT("Active Unreal project file was not found: %s"), *ProjectPath));
		return Result;
	}

	const FString Arguments = FString::Printf(
		TEXT("%s Linux Development -Project=\"%s\" -WaitMutex -NoHotReloadFromIDE"),
		*TargetName,
		*ProjectPath);

	uint32 ProcessId = 0;
	FProcHandle BuildProcess = FPlatformProcess::CreateProc(
		*BuildScript,
		*Arguments,
		true,
		false,
		false,
		&ProcessId,
		0,
		*ProjectDirectory,
		nullptr);

	if (!BuildProcess.IsValid())
	{
		Result.bSuccess = false;
		Result.Errors.Add(FString::Printf(
			TEXT("Failed to start Linux Unreal Build Tool: %s %s"),
			*BuildScript,
			*Arguments));
		return Result;
	}

	FPlatformProcess::CloseProc(BuildProcess);

	UE_LOG(
		LogUnrealOpenCoder,
		Log,
		TEXT("CppActions: Started Linux Unreal Build Tool process."));

	Result.bSuccess = true;
	Result.ResultMessage =
		TEXT("Linux Unreal Build Tool started. "
		     "Restart the Unreal Editor after the build succeeds to load the new binaries.");
	return Result;
#else
	Result.bSuccess = false;
	Result.Errors.Add(TEXT("Unreal OpenCoder's compile action supports Linux only."));
	Result.ResultMessage = TEXT("Linux Unreal Build Tool is unavailable on this platform.");
	return Result;
#endif
}

FUnrealOpenCoderActionResult FUnrealOpenCoderCppActions::ExecuteRegenerateProjectFiles(FUnrealOpenCoderActionResult& Result)
{
	FString ProjectPath = FPaths::GetProjectFilePath();

	IDesktopPlatform* DesktopPlatform = FDesktopPlatformModule::Get();
	if (DesktopPlatform)
	{
		bool bSuccess = DesktopPlatform->GenerateProjectFiles(
			FPaths::RootDir(),
			ProjectPath,
			GWarn
		);

		if (bSuccess)
		{
			Result.bSuccess = true;
			Result.ResultMessage = TEXT("Project files regenerated successfully.");
		}
		else
		{
			Result.Errors.Add(TEXT("Failed to regenerate project files."));
		}
	}
	else
	{
		Result.Errors.Add(TEXT("Desktop platform module not available."));
	}

	return Result;
}

bool FUnrealOpenCoderCppActions::ValidateCodeSafety(const FString& Code, TArray<FString>& OutViolations) const
{
	static const TArray<FString> DenyPatterns = {
		TEXT("system("),
		TEXT("exec("),
		TEXT("popen("),
		TEXT("ShellExecute"),
		TEXT("CreateProcess"),
		TEXT("WinExec"),
		TEXT("DeleteFileA"),
		TEXT("DeleteFileW"),
		TEXT("RemoveDirectoryA"),
		TEXT("RemoveDirectoryW"),
		TEXT("FPlatformProcess::CreateProc"),  // Only allowed via our own BuildActions
		TEXT("#include <windows.h>"),
		TEXT("#include <stdlib.h>"),
		TEXT("__asm"),
		TEXT("asm("),
		TEXT("__declspec(dllexport)"),
	};

	bool bSafe = true;
	for (const FString& Pattern : DenyPatterns)
	{
		if (Code.Contains(Pattern))
		{
			OutViolations.Add(FString::Printf(TEXT("Denied pattern: '%s'"), *Pattern));
			bSafe = false;
		}
	}

	return bSafe;
}

bool FUnrealOpenCoderCppActions::WriteFileWithBackup(const FString& FilePath, const FString& Content)
{
	// Backup existing file if it exists
	if (FPaths::FileExists(FilePath))
	{
		FString BackupDir = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("UnrealOpenCoder"), TEXT("Backups"),
			FDateTime::UtcNow().ToString(TEXT("%Y%m%d_%H%M%S")));
		IFileManager::Get().MakeDirectory(*BackupDir, true);

		FString BackupPath = FPaths::Combine(BackupDir, FPaths::GetCleanFilename(FilePath));
		IFileManager::Get().Copy(*BackupPath, *FilePath);
		UE_LOG(LogUnrealOpenCoder, Log, TEXT("CppActions: Backed up %s -> %s"), *FilePath, *BackupPath);
	}

	return FFileHelper::SaveStringToFile(Content, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
