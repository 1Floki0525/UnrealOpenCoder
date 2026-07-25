// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

/**
 * Enhanced Input actions for UnrealOpenCoder.
 *
 * Provides programmatic creation and modification of Enhanced Input assets:
 * - create_input_action: Create a UInputAction data asset (IA_*)
 * - create_input_mapping_context: Create a UInputMappingContext data asset (IMC_*)
 * - add_input_mapping: Add a key→action binding to an existing IMC (with optional modifiers/triggers)
 *
 * These tools eliminate the need for manual editor interaction when configuring
 * the Enhanced Input System, upholding the zero-manual-steps protocol.
 */
class UNREALOPENCODERACTIONS_API FUnrealOpenCoderInputActions : public IUnrealOpenCoderActionExecutor
{
public:
	FUnrealOpenCoderInputActions();
	virtual ~FUnrealOpenCoderInputActions();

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
	FUnrealOpenCoderActionResult ExecuteCreateInputAction(const TSharedRef<FJsonObject>& Params);
	FUnrealOpenCoderActionResult ExecuteCreateInputMappingContext(const TSharedRef<FJsonObject>& Params);
	FUnrealOpenCoderActionResult ExecuteAddInputMapping(const TSharedRef<FJsonObject>& Params);
};
