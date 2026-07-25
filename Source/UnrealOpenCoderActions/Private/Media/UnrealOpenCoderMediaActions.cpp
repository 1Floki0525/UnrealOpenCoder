// Copyright UnrealOpenCoder. All Rights Reserved.

#include "Media/UnrealOpenCoderMediaActions.h"
#include "UnrealOpenCoderCoreModule.h"

FUnrealOpenCoderMediaActions::FUnrealOpenCoderMediaActions() {}
FUnrealOpenCoderMediaActions::~FUnrealOpenCoderMediaActions() {}
FName FUnrealOpenCoderMediaActions::GetActionName() const { return FName(TEXT("Media")); }
FText FUnrealOpenCoderMediaActions::GetDisplayName() const { return FText::FromString(TEXT("Media Actions")); }
EUnrealOpenCoderActionCategory FUnrealOpenCoderMediaActions::GetCategory() const { return EUnrealOpenCoderActionCategory::Texture; }
EUnrealOpenCoderRiskLevel FUnrealOpenCoderMediaActions::GetDefaultRiskLevel() const { return EUnrealOpenCoderRiskLevel::Medium; }
FUnrealOpenCoderActionPlan FUnrealOpenCoderMediaActions::PreviewAction(const TSharedRef<FJsonObject>& Params) { return FUnrealOpenCoderActionPlan(); }
FUnrealOpenCoderActionResult FUnrealOpenCoderMediaActions::ExecuteAction(const TSharedRef<FJsonObject>& Params) { FUnrealOpenCoderActionResult R; R.ResultMessage = TEXT("Stub: not yet implemented"); return R; }
bool FUnrealOpenCoderMediaActions::CanUndo() const { return false; }
bool FUnrealOpenCoderMediaActions::UndoAction() { return false; }
TArray<FString> FUnrealOpenCoderMediaActions::GetSupportedToolNames() const { return TArray<FString>(); }
bool FUnrealOpenCoderMediaActions::ValidateParams(const TSharedRef<FJsonObject>& Params, TArray<FString>& OutErrors) const { return true; }
