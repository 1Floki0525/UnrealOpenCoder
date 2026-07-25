// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderLLMClientFactory.h"
#include "UnrealOpenCoderCoreModule.h"
#include "UnrealOpenCoderSettings.h"
#include "UnrealOpenCoderClaudeClient.h"
#include "UnrealOpenCoderOpenAICompatClient.h"
#include "UnrealOpenCoderCopilotClient.h"
#include "UnrealOpenCoderGeminiClient.h"
#include "UnrealOpenCoderModelRegistry.h"

TSharedPtr<IUnrealOpenCoderLLMClient> FUnrealOpenCoderLLMClientFactory::CreateClient()
{
	const UUnrealOpenCoderDeveloperSettings* Settings = UUnrealOpenCoderDeveloperSettings::Get();
	if (!Settings)
	{
		UE_LOG(LogUnrealOpenCoder, Error, TEXT("LLMClientFactory: Could not load UUnrealOpenCoderDeveloperSettings."));
		return nullptr;
	}
	return CreateClientForProvider(Settings->ActiveProvider, Settings);
}

TSharedPtr<IUnrealOpenCoderLLMClient> FUnrealOpenCoderLLMClientFactory::CreateClientForProvider(
	EUnrealOpenCoderProvider Provider,
	const UUnrealOpenCoderDeveloperSettings* Settings)
{
	if (!Settings)
	{
		UE_LOG(LogUnrealOpenCoder, Error, TEXT("LLMClientFactory: Null settings passed to CreateClientForProvider."));
		return nullptr;
	}

	FString ModelId = Settings->GetEffectiveModel();
	FString Endpoint = Settings->GetEffectiveEndpoint();
	FString ApiKey = Settings->GetActiveApiKey();

	UE_LOG(LogUnrealOpenCoder, Log, TEXT("LLMClientFactory: Creating client for provider=%d model=%s"),
		(int32)Provider, *ModelId);

	// -------------------------------------------------------------------------
	// Anthropic (Claude) — uses UnrealOpenCoderClaudeClient (Anthropic Messages API)
	// -------------------------------------------------------------------------
	if (Provider == EUnrealOpenCoderProvider::Anthropic)
	{
		TSharedPtr<FUnrealOpenCoderClaudeClient> Client = MakeShared<FUnrealOpenCoderClaudeClient>();
		Client->SetEndpoint(Endpoint);
		Client->SetApiKey(ApiKey);
		Client->SetModel(ModelId);
		Client->SetMaxTokens(Settings->MaxResponseTokens);
		return Client;
	}

	// -------------------------------------------------------------------------
	// Google Gemini — uses UnrealOpenCoderGeminiClient (Google Generative Language API)
	// -------------------------------------------------------------------------
	if (Provider == EUnrealOpenCoderProvider::Google)
	{
		TSharedPtr<FUnrealOpenCoderGeminiClient> Client = MakeShared<FUnrealOpenCoderGeminiClient>();
		Client->SetApiKey(ApiKey);
		Client->SetModel(ModelId);
		Client->SetBaseUrl(Settings->GeminiBaseUrl);
		Client->SetMaxTokens(Settings->MaxResponseTokens);
		Client->SetThinkingBudget(Settings->GeminiThinkingBudgetTokens);
		Client->SetReasoningEffort(Settings->GeminiReasoningEffort);
		return Client;
	}

	// -------------------------------------------------------------------------
	// GitHub Copilot
	// -------------------------------------------------------------------------
	if (Provider == EUnrealOpenCoderProvider::GitHubCopilot)
	{
		TSharedPtr<FUnrealOpenCoderCopilotClient> Client = MakeShared<FUnrealOpenCoderCopilotClient>();
		Client->SetModel(Settings->CopilotModelId);
		Client->SetMaxTokens(Settings->MaxResponseTokens);
		return Client;
	}

	// -------------------------------------------------------------------------
	// All other providers — use UnrealOpenCoderOpenAICompatClient
	// -------------------------------------------------------------------------
	TSharedPtr<FUnrealOpenCoderOpenAICompatClient> Client = MakeShared<FUnrealOpenCoderOpenAICompatClient>();
	Client->SetProvider(Provider);
	Client->SetEndpoint(Endpoint);
	Client->SetApiKey(ApiKey);
	Client->SetModel(ModelId);
	Client->SetMaxTokens(Settings->MaxResponseTokens);

	// =========================================================================
	// FIX: Auto-disable streaming for local providers (Ollama, LM Studio, Custom)
	//
	// Local model servers (Ollama, LiteLLM, LM Studio) do NOT reliably support
	// OpenAI-style SSE streaming for tool calls. Symptoms:
	//   - Requests hang indefinitely
	//   - Partial/malformed JSON tool call arguments
	//   - Raw JSON returned instead of proper SSE events
	//   - "Payload is incomplete" warnings from UE HTTP module
	//
	// The fix: disable streaming for local providers and use synchronous
	// /v1/chat/completions responses instead. The non-streaming code path in
	// HandleRequestComplete parses the full JSON response body directly.
	//
	// Users can override by explicitly enabling streaming in the UI setting.
	// =========================================================================
	const bool bIsLocalProvider = (Provider == EUnrealOpenCoderProvider::Ollama ||
	                               Provider == EUnrealOpenCoderProvider::LMStudio);
	if (bIsLocalProvider)
	{
		Client->SetStreamingEnabled(false);
		UE_LOG(LogUnrealOpenCoder, Log, TEXT("LLMClientFactory: Streaming auto-disabled for local provider %s (non-SSE compatible)."),
			*ModelId);

		// Pass Ollama context size (num_ctx) — defaults to 8192 in settings.
		// Ollama's internal default is only 2048, which is far too small for UnrealOpenCoder's
		// system prompt + 93 tool schemas + project context.
		// Roo Code native-ollama.ts: passes options.num_ctx when ollamaNumCtx is set.
		if (Settings->OllamaContextSize > 0)
		{
			Client->SetOllamaContextSize(Settings->OllamaContextSize);
			UE_LOG(LogUnrealOpenCoder, Log, TEXT("LLMClientFactory: Ollama num_ctx = %d"), Settings->OllamaContextSize);
		}
	}

	switch (Provider)
	{
	case EUnrealOpenCoderProvider::OpenAI:
		Client->SetReasoningEffort(Settings->OpenAiReasoningEffort);
		break;

	case EUnrealOpenCoderProvider::Azure:
		// Azure OpenAI Service wire format (ported from Roo Code openai.ts AzureOpenAI client):
		//   - Auth:  'api-key' header (NOT 'Authorization: Bearer')
		//   - URL:   https://{resource}.openai.azure.com/openai/deployments/{deployment}/chat/completions?api-version=...
		//   - API:   Chat Completions only (Responses API NOT supported by Azure)
		// The client auto-activates Azure wire format when AzureApiVersion is set OR
		// when the BaseUrl contains ".azure.com" (see IsAzureUrl() in the client).
		Client->SetAzureApiVersion(Settings->AzureApiVersion.IsEmpty() ? TEXT("2024-02-01") : Settings->AzureApiVersion);
		Client->SetReasoningEffort(EUnrealOpenCoderReasoningEffort::Disabled);  // Azure does not support reasoning_effort
		UE_LOG(LogUnrealOpenCoder, Log, TEXT("LLMClientFactory: Azure OpenAI — resource=%s deployment=%s api-version=%s"),
			*Settings->AzureBaseUrl, *Settings->AzureDeploymentName,
			*(Settings->AzureApiVersion.IsEmpty() ? TEXT("2024-02-01") : Settings->AzureApiVersion));
		break;

	case EUnrealOpenCoderProvider::DeepSeek:
	{
		// deepseek-reasoner supports reasoning effort mapping
		bool bIsReasoner = ModelId.Contains(TEXT("reasoner"));
		Client->SetReasoningEffort(bIsReasoner ? EUnrealOpenCoderReasoningEffort::Medium : EUnrealOpenCoderReasoningEffort::Disabled);
		break;
	}
	case EUnrealOpenCoderProvider::OpenRouter:
	case EUnrealOpenCoderProvider::Ollama:
	case EUnrealOpenCoderProvider::LMStudio:
	case EUnrealOpenCoderProvider::Mistral:
	case EUnrealOpenCoderProvider::xAI:
	case EUnrealOpenCoderProvider::Custom:
	default:
		Client->SetReasoningEffort(EUnrealOpenCoderReasoningEffort::Disabled);
		break;
	}

	return Client;
}

FString FUnrealOpenCoderLLMClientFactory::GetActiveProviderDisplayName()
{
	const UUnrealOpenCoderDeveloperSettings* Settings = UUnrealOpenCoderDeveloperSettings::Get();
	if (!Settings) return TEXT("Unknown");

	FString ModelId = Settings->GetEffectiveModel();

	switch (Settings->ActiveProvider)
	{
	case EUnrealOpenCoderProvider::Anthropic:
		return FString::Printf(TEXT("Claude | %s"), *ModelId);
	case EUnrealOpenCoderProvider::OpenAI:
		return FString::Printf(TEXT("OpenAI | %s"), *ModelId);
	case EUnrealOpenCoderProvider::Azure:
		// Show deployment name — it's the "model" from Azure's perspective
		return ModelId.IsEmpty()
			? TEXT("Azure OpenAI | (no deployment)")
			: FString::Printf(TEXT("Azure OpenAI | %s"), *ModelId);
	case EUnrealOpenCoderProvider::Google:
		return FString::Printf(TEXT("Gemini | %s"), *ModelId);
	case EUnrealOpenCoderProvider::DeepSeek:
		return FString::Printf(TEXT("DeepSeek | %s"), *ModelId);
	case EUnrealOpenCoderProvider::Mistral:
		return FString::Printf(TEXT("Mistral | %s"), *ModelId);
	case EUnrealOpenCoderProvider::xAI:
		return FString::Printf(TEXT("xAI | %s"), *ModelId);
	case EUnrealOpenCoderProvider::OpenRouter:
		return FString::Printf(TEXT("OpenRouter | %s"), *ModelId);
	case EUnrealOpenCoderProvider::Ollama:
		return FString::Printf(TEXT("Ollama (local) | %s"), *ModelId);
	case EUnrealOpenCoderProvider::LMStudio:
		return FString::Printf(TEXT("LM Studio (local) | %s"), *ModelId);
	case EUnrealOpenCoderProvider::Custom:
		return FString::Printf(TEXT("Custom | %s"), *ModelId);
	case EUnrealOpenCoderProvider::GitHubCopilot:
		return FString::Printf(TEXT("GitHub Copilot | %s"), *ModelId);
	default:
		return ModelId;
	}
}
