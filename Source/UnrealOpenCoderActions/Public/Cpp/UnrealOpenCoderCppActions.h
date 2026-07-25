// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

class UNREALOPENCODERACTIONS_API FUnrealOpenCoderCppActions : public IUnrealOpenCoderActionExecutor
{
public:
    FUnrealOpenCoderCppActions();
    virtual ~FUnrealOpenCoderCppActions();

    virtual FName GetActionName() const override;
    virtual FText GetDisplayName() const override;
    virtual EUnrealOpenCoderActionCategory GetCategory() const override;
    virtual EUnrealOpenCoderRiskLevel GetDefaultRiskLevel() const override;
    virtual FUnrealOpenCoderActionPlan PreviewAction(const TSharedRef<FJsonObject>& Params) override;
    virtual FUnrealOpenCoderActionResult ExecuteAction(const TSharedRef<FJsonObject>& Params) override;
    virtual bool CanUndo() const override;
    virtual bool UndoAction() override;
    virtual TArray<FString> GetSupportedToolNames() const override;
    virtual bool ValidateParams(const TSharedRef<FJsonObject>& Params, TArray<FString>& OutErrors) const override;

private:
    FUnrealOpenCoderActionResult ExecuteCreateCppClass(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
    FUnrealOpenCoderActionResult ExecuteModifyCppFile(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
    FUnrealOpenCoderActionResult ExecuteTriggerCompile(FUnrealOpenCoderActionResult& Result);
    FUnrealOpenCoderActionResult ExecuteRegenerateProjectFiles(FUnrealOpenCoderActionResult& Result);

    /** Validate generated code for dangerous patterns */
    bool ValidateCodeSafety(const FString& Code, TArray<FString>& OutViolations) const;

    /** Write a file to disk with backup */
    bool WriteFileWithBackup(const FString& FilePath, const FString& Content);
};
