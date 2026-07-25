// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"
#include "UnrealOpenCoderTypes.h"

/**
 * Factory for creating the correct IUnrealOpenCoderLLMClient implementation
 * based on the currently selected provider in UUnrealOpenCoderDeveloperSettings.
 *
 * Usage:
 *   TSharedPtr<IUnrealOpenCoderLLMClient> Client = FUnrealOpenCoderLLMClientFactory::CreateClient();
 *   // Wires up all settings from UUnrealOpenCoderDeveloperSettings automatically.
 *
 * To force a specific provider (e.g. for testing):
 *   TSharedPtr<IUnrealOpenCoderLLMClient> Client = FUnrealOpenCoderLLMClientFactory::CreateClientForProvider(
 *       EUnrealOpenCoderProvider::OpenAI, Settings);
 */
class UNREALOPENCODERLLM_API FUnrealOpenCoderLLMClientFactory
{
public:
	/**
	 * Create the client for the currently configured active provider.
	 * Reads all configuration from UUnrealOpenCoderDeveloperSettings::Get().
	 * Returns nullptr if the provider is not configured (missing API key, etc.).
	 */
	static TSharedPtr<IUnrealOpenCoderLLMClient> CreateClient();

	/**
	 * Create a client for a specific provider using the given settings object.
	 */
	static TSharedPtr<IUnrealOpenCoderLLMClient> CreateClientForProvider(
		EUnrealOpenCoderProvider Provider,
		const class UUnrealOpenCoderDeveloperSettings* Settings
	);

	/**
	 * Get a human-readable display name for the current provider + model combination.
	 * Used for display in the chat panel header.
	 */
	static FString GetActiveProviderDisplayName();
};
