// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderTypes.h"

/**
 * Static model info database for all supported providers.
 * Modeled after Roo Code's model records in Roo Code's packages/types/src/providers directory.
 *
 * FUnrealOpenCoderModelRegistry::GetModelInfo() returns capability data (context window,
 * max tokens, thinking support, pricing) for any known model ID.
 * Unknown models get safe defaults.
 */
class UNREALOPENCODERLLM_API FUnrealOpenCoderModelRegistry
{
public:
	/**
	 * Look up model info for a given provider + model ID.
	 * Returns reasonable defaults if the model is not found in the registry.
	 */
	static FUnrealOpenCoderModelInfo GetModelInfo(EUnrealOpenCoderProvider Provider, const FString& ModelId);

	/**
	 * Get all known model IDs for a given provider.
	 */
	static TArray<FString> GetKnownModelIds(EUnrealOpenCoderProvider Provider);

	/**
	 * Get all known models for a provider as FUnrealOpenCoderModelInfo structs.
	 */
	static TArray<FUnrealOpenCoderModelInfo> GetKnownModels(EUnrealOpenCoderProvider Provider);

	/**
	 * Returns true if the model is known to support extended thinking (Anthropic budget_tokens
	 * or OpenAI reasoning effort or Gemini thinkingBudget).
	 */
	static bool ModelSupportsThinking(EUnrealOpenCoderProvider Provider, const FString& ModelId);

	/**
	 * Returns true if the model is known to support Anthropic's 1M context beta.
	 */
	static bool ModelSupports1MContext(EUnrealOpenCoderProvider Provider, const FString& ModelId);

private:
	// ----------------------------------------------------------------
	// Anthropic (Claude) models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetAnthropicModels();

	// ----------------------------------------------------------------
	// OpenAI models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetOpenAIModels();

	// ----------------------------------------------------------------
	// Google Gemini models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetGeminiModels();

	// ----------------------------------------------------------------
	// DeepSeek models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetDeepSeekModels();

	// ----------------------------------------------------------------
	// Mistral models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetMistralModels();

	// ----------------------------------------------------------------
	// xAI (Grok) models
	// ----------------------------------------------------------------
	static TArray<FUnrealOpenCoderModelInfo> GetxAIModels();
};
