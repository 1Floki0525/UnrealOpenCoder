// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

class UWorld;

class UNREALOPENCODERACTIONS_API FUnrealOpenCoderLevelActions : public IUnrealOpenCoderActionExecutor
{
public:
    FUnrealOpenCoderLevelActions();
    virtual ~FUnrealOpenCoderLevelActions();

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
    FUnrealOpenCoderActionResult ExecuteSpawnActor(const TSharedRef<FJsonObject>& Params, UWorld* World);
    FUnrealOpenCoderActionResult ExecutePlaceLight(const TSharedRef<FJsonObject>& Params, UWorld* World);
    FUnrealOpenCoderActionResult ExecuteModifyWorldSettings(const TSharedRef<FJsonObject>& Params, UWorld* World);
};
