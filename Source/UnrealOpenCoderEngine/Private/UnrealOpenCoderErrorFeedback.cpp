// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderErrorFeedback.h"

FUnrealOpenCoderErrorFeedback::FUnrealOpenCoderErrorFeedback() {}
FUnrealOpenCoderErrorFeedback::~FUnrealOpenCoderErrorFeedback() {}

FString FUnrealOpenCoderErrorFeedback::FormatCompilationErrors(const TArray<FString>& Errors)
{
	FString Result = TEXT("Compilation Errors:\n");
	for (const FString& Error : Errors) { Result += FString::Printf(TEXT("- %s\n"), *Error); }
	return Result;
}

FString FUnrealOpenCoderErrorFeedback::FormatBuildErrors(const FString& BuildOutput) { return FString::Printf(TEXT("Build Output:\n%s"), *BuildOutput); }
bool FUnrealOpenCoderErrorFeedback::ShouldRetry(const FGuid& ActionId) const { return GetRetryCount(ActionId) < MaxRetries; }
void FUnrealOpenCoderErrorFeedback::RecordRetry(const FGuid& ActionId) { RetryCountMap.FindOrAdd(ActionId)++; }
void FUnrealOpenCoderErrorFeedback::ResetRetries(const FGuid& ActionId) { RetryCountMap.Remove(ActionId); }
int32 FUnrealOpenCoderErrorFeedback::GetRetryCount(const FGuid& ActionId) const { const int32* Count = RetryCountMap.Find(ActionId); return Count ? *Count : 0; }
