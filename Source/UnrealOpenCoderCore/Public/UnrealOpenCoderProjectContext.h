// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderTypes.h"
#include "UnrealOpenCoderProjectContext.generated.h"

/**
 * Serializable snapshot of the current project state.
 * Sent to the AI as context with every request.
 */
USTRUCT(BlueprintType)
struct UNREALOPENCODERCORE_API FUnrealOpenCoderProjectContext
{
	GENERATED_BODY()

	/** Name of the Unreal project */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	FString ProjectName;

	/** Engine version string (e.g. "5.5.0") */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	FString EngineVersion;

	/** Absolute path to the project root */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	FString ProjectRootPath;

	/** Content directory tree entries */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FUnrealOpenCoderFileEntry> ContentTree;

	/** Source directory tree entries */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FUnrealOpenCoderFileEntry> SourceTree;

	/** Config directory tree entries */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FUnrealOpenCoderFileEntry> ConfigTree;

	/** All registered assets in the project */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FUnrealOpenCoderAssetEntry> Assets;

	/** Summary counts by asset type */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TMap<FString, int32> AssetCountsByClass;

	/** Currently loaded/open level path */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	FString CurrentLevelPath;

	/** List of modules in the project (from .uproject) */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FString> ProjectModules;

	/** List of enabled plugins */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FString> EnabledPlugins;

	/** Target platform(s) configured */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	TArray<FString> TargetPlatforms;

	/** Timestamp of when this context was captured */
	UPROPERTY(BlueprintReadOnly, Category = "UnrealOpenCoder")
	FDateTime CaptureTimestamp;

	FUnrealOpenCoderProjectContext()
		: CaptureTimestamp(FDateTime::UtcNow())
	{
	}

	/** Serialize the entire context to a compressed string for the AI system prompt */
	FString ToContextString() const;

	/** Estimate the approximate token count of the serialized context */
	int32 EstimateTokenCount() const;
};
