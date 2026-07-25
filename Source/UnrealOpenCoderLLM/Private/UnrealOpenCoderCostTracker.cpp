// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderCostTracker.h"
#include "UnrealOpenCoderCoreModule.h"

FUnrealOpenCoderCostTracker::FUnrealOpenCoderCostTracker() {}

// ============================================================================
// Claude Model Pricing (USD per 1M tokens, as of 2025)
// Based on Roo Code's cost.ts + Anthropic pricing page
// ============================================================================

FUnrealOpenCoderModelPricing FUnrealOpenCoderCostTracker::GetModelPricing(EUnrealOpenCoderClaudeModel Model)
{
	FUnrealOpenCoderModelPricing Pricing;

	switch (Model)
	{
	case EUnrealOpenCoderClaudeModel::Sonnet_4_6:
		// Claude Sonnet 4.6 / Claude Sonnet 4 pricing
		Pricing.InputPricePerMillion = 3.0f;
		Pricing.OutputPricePerMillion = 15.0f;
		Pricing.CacheWritePricePerMillion = 3.75f;   // 1.25x input
		Pricing.CacheReadPricePerMillion = 0.30f;    // 0.1x input
		break;

	case EUnrealOpenCoderClaudeModel::Sonnet_4_5:
		// Claude Sonnet 4.5 pricing
		Pricing.InputPricePerMillion = 3.0f;
		Pricing.OutputPricePerMillion = 15.0f;
		Pricing.CacheWritePricePerMillion = 3.75f;
		Pricing.CacheReadPricePerMillion = 0.30f;
		break;

	case EUnrealOpenCoderClaudeModel::Opus_4_6:
		// Claude Opus 4.6 / Claude Opus 4 pricing
		Pricing.InputPricePerMillion = 15.0f;
		Pricing.OutputPricePerMillion = 75.0f;
		Pricing.CacheWritePricePerMillion = 18.75f;  // 1.25x input
		Pricing.CacheReadPricePerMillion = 1.50f;    // 0.1x input
		break;

	case EUnrealOpenCoderClaudeModel::Opus_4_5:
		// Claude Opus 4.5 pricing
		Pricing.InputPricePerMillion = 15.0f;
		Pricing.OutputPricePerMillion = 75.0f;
		Pricing.CacheWritePricePerMillion = 18.75f;
		Pricing.CacheReadPricePerMillion = 1.50f;
		break;

	case EUnrealOpenCoderClaudeModel::Haiku_4:
		// Claude Haiku 4 pricing (fastest, cheapest)
		Pricing.InputPricePerMillion = 0.80f;
		Pricing.OutputPricePerMillion = 4.0f;
		Pricing.CacheWritePricePerMillion = 1.0f;
		Pricing.CacheReadPricePerMillion = 0.08f;
		break;

	case EUnrealOpenCoderClaudeModel::Custom:
	default:
		// Use Sonnet 4.6 as fallback estimate
		Pricing.InputPricePerMillion = 3.0f;
		Pricing.OutputPricePerMillion = 15.0f;
		Pricing.CacheWritePricePerMillion = 3.75f;
		Pricing.CacheReadPricePerMillion = 0.30f;
		break;
	}

	return Pricing;
}

FUnrealOpenCoderRequestCost FUnrealOpenCoderCostTracker::CalculateRequestCost(
	EUnrealOpenCoderClaudeModel Model,
	const FUnrealOpenCoderTokenUsage& Usage)
{
	FUnrealOpenCoderModelPricing Pricing = GetModelPricing(Model);
	FUnrealOpenCoderRequestCost Cost;

	// Anthropic billing model: InputTokens does NOT include cached tokens
	// Total input = base input + cache creation + cache reads
	// (matches Roo Code's calculateApiCostAnthropic)
	int32 BaseInputTokens = Usage.InputTokens;
	int32 CacheCreationTokens = Usage.CacheCreationInputTokens;
	int32 CacheReadTokens = Usage.CacheReadInputTokens;

	// Cost = (tokens / 1,000,000) * price_per_million
	Cost.InputCost = (BaseInputTokens / 1000000.0f) * Pricing.InputPricePerMillion;
	Cost.OutputCost = (Usage.OutputTokens / 1000000.0f) * Pricing.OutputPricePerMillion;
	Cost.CacheWriteCost = (CacheCreationTokens / 1000000.0f) * Pricing.CacheWritePricePerMillion;
	Cost.CacheReadCost = (CacheReadTokens / 1000000.0f) * Pricing.CacheReadPricePerMillion;

	Cost.TotalCost = Cost.InputCost + Cost.OutputCost + Cost.CacheWriteCost + Cost.CacheReadCost;

	return Cost;
}

FUnrealOpenCoderRequestCost FUnrealOpenCoderCostTracker::CalculateCost(
	EUnrealOpenCoderProvider Provider,
	const FString& ModelSlug,
	const FUnrealOpenCoderTokenUsage& Usage)
{
	// Convert slug to simple enum logic to use existing mechanism
	EUnrealOpenCoderClaudeModel Model = EUnrealOpenCoderClaudeModel::Custom;

	if (Provider == EUnrealOpenCoderProvider::Anthropic)
	{
		if (ModelSlug.Contains("claude-3-7-sonnet")) Model = EUnrealOpenCoderClaudeModel::Sonnet_4_6; // Mapping logic...
		else if (ModelSlug.Contains("claude-3-5-sonnet")) Model = EUnrealOpenCoderClaudeModel::Sonnet_4_5;
		else if (ModelSlug.Contains("claude-3-opus")) Model = EUnrealOpenCoderClaudeModel::Opus_4_5; // Approximate map
		else if (ModelSlug.Contains("claude-3-5-haiku")) Model = EUnrealOpenCoderClaudeModel::Haiku_4; // Approximate map
	}

	return CalculateRequestCost(Model, Usage);
}

FString FUnrealOpenCoderCostTracker::FormatCost(float Cost)
{
	if (Cost < 0.001f)
	{
		return TEXT("< $0.001");
	}
	else if (Cost < 0.01f)
	{
		return FString::Printf(TEXT("$%.4f"), Cost);
	}
	else if (Cost < 1.0f)
	{
		return FString::Printf(TEXT("$%.3f"), Cost);
	}
	else
	{
		return FString::Printf(TEXT("$%.2f"), Cost);
	}
}

void FUnrealOpenCoderCostTracker::AddRequestCost(const FUnrealOpenCoderRequestCost& RequestCost)
{
	SessionTotalCost += RequestCost.TotalCost;
	SessionRequestCount++;
	CostSinceLastReset += RequestCost.TotalCost;
	RequestCountSinceLastReset++;
}

void FUnrealOpenCoderCostTracker::AddRequestCost(EUnrealOpenCoderProvider Provider, const FString& ModelSlug, const FUnrealOpenCoderTokenUsage& Usage)
{
	FUnrealOpenCoderRequestCost ReqCost = CalculateCost(Provider, ModelSlug, Usage);
	AddRequestCost(ReqCost);
}

void FUnrealOpenCoderCostTracker::Reset()
{
	SessionTotalCost = 0.0f;
	SessionRequestCount = 0;
	CostSinceLastReset = 0.0f;
	RequestCountSinceLastReset = 0;
}

void FUnrealOpenCoderCostTracker::ResetTrackingBaseline()
{
	CostSinceLastReset = 0.0f;
	RequestCountSinceLastReset = 0;
}
