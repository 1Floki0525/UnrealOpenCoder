// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"
#include "UnrealOpenCoderProjectContext.h"

class UNREALOPENCODERENGINE_API FUnrealOpenCoderContextGatherer : public IUnrealOpenCoderContextGatherer
{
public:
	FUnrealOpenCoderContextGatherer();
	virtual ~FUnrealOpenCoderContextGatherer();

	virtual FString BuildContextString() override;
	virtual FString GetFileTreeString() override;
	virtual FString GetAssetSummaryString() override;
	virtual FString GetSettingsSnapshotString() override;
	virtual FString GetClassHierarchyString() override;
	virtual int32 EstimateTokenCount() const override;

	/** Build a full project context object */
	FUnrealOpenCoderProjectContext BuildProjectContext();

private:
	FUnrealOpenCoderProjectContext CachedContext;
	FDateTime LastCaptureTime;
	static const int32 CacheValiditySeconds = 30;
};
