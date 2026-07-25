// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

/**
 * FUnrealOpenCoderDiagnosticsActions
 *
 * Runtime diagnostics tools:
 *   - read_message_log: Capture the Output Log (errors, warnings, asserts)
 *
 * These are read-only observation tools that let the AI see runtime issues
 * without needing to launch PIE. The Output Log captures Blueprint errors,
 * Accessed None warnings, asset loading failures, and C++ asserts.
 */
class UNREALOPENCODERACTIONS_API FUnrealOpenCoderDiagnosticsActions : public IUnrealOpenCoderActionExecutor
{
public:
	FUnrealOpenCoderDiagnosticsActions();
	virtual ~FUnrealOpenCoderDiagnosticsActions();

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
	/**
	 * Read recent entries from the Output Log.
	 *
	 * Captures the last N messages from GLog, optionally filtered by
	 * category (LogBlueprintUserMessages, LogScript, etc.) or severity
	 * (Error, Warning, Display).
	 */
	FUnrealOpenCoderActionResult ExecuteReadMessageLog(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
};
