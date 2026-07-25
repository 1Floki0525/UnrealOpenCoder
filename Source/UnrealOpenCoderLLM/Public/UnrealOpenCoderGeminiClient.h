// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"
#include "UnrealOpenCoderTypes.h"
#include "Interfaces/IHttpRequest.h"

/**
 * Google Gemini API client.
 *
 * Wire format: POST generativelanguage.googleapis.com/v1beta/models/{model}:streamGenerateContent
 * Authentication: ?key=<API_KEY> query parameter (Google AI Studio) or Bearer token (Vertex).
 *
 * Supports:
 *   - Gemini 2.5 Pro/Flash: thinking budget (thinkingConfig.thinkingBudget = N, includeThoughts=true)
 *   - Gemini 3.x: reasoning effort (thinkingConfig.thinkingLevel = "low"/"medium"/"high")
 *   - Non-thinking models (1.5, 2.0): no thinkingConfig sent (avoids 400 errors)
 *   - Tool calling via functionDeclarations (maps to UnrealOpenCoder tool schemas)
 *   - Streaming via SSE (ndjson chunks with generationComplete)
 *
 * Adapted from Roo Code's GeminiHandler + getGeminiReasoning — adapted for C++ UE5 HTTP pipeline.
 */
class UNREALOPENCODERLLM_API FUnrealOpenCoderGeminiClient : public IUnrealOpenCoderLLMClient
{
public:
	FUnrealOpenCoderGeminiClient();
	virtual ~FUnrealOpenCoderGeminiClient();

	// IUnrealOpenCoderLLMClient interface
	virtual void SendMessage(
		const TArray<FUnrealOpenCoderMessage>& ConversationHistory,
		const FString& SystemPrompt,
		const TArray<TSharedPtr<FJsonObject>>& ToolSchemas
	) override;
	virtual void CancelRequest() override;
	virtual bool IsRequestInFlight() const override;
	virtual FOnUnrealOpenCoderStreamingText& OnStreamingText() override { return StreamingTextDelegate; }
	virtual FOnUnrealOpenCoderToolCallReceived& OnToolCallReceived() override { return ToolCallReceivedDelegate; }
	virtual FOnUnrealOpenCoderMessageAdded& OnMessageComplete() override { return MessageCompleteDelegate; }
	virtual FOnUnrealOpenCoderRequestStarted& OnRequestStarted() override { return RequestStartedDelegate; }
	virtual FOnUnrealOpenCoderRequestCompleted& OnRequestCompleted() override { return RequestCompletedDelegate; }
	virtual FOnUnrealOpenCoderErrorReceived& OnErrorReceived() override { return ErrorReceivedDelegate; }
	virtual FOnUnrealOpenCoderTokenUsageUpdated& OnTokenUsageUpdated() override { return TokenUsageUpdatedDelegate; }

	// Configuration
	void SetApiKey(const FString& InApiKey);
	void SetModel(const FString& InModelId);
	void SetBaseUrl(const FString& InBaseUrl);  // empty = official API
	void SetMaxTokens(int32 InMaxTokens);
	void SetThinkingBudget(int32 InBudgetTokens); // 0 = disable, >0 = budget (Gemini 2.5)
	void SetReasoningEffort(EUnrealOpenCoderReasoningEffort InEffort); // Gemini 3.x

	const FUnrealOpenCoderTokenUsage& GetLastTokenUsage() const { return LastTokenUsage; }

private:
	/** Build the generateContent request body */
	TSharedPtr<FJsonObject> BuildRequestBody(
		const TArray<FUnrealOpenCoderMessage>& History,
		const FString& SystemPrompt,
		const TArray<TSharedPtr<FJsonObject>>& ToolSchemas
	) const;

	/** Convert history to Gemini 'contents' format */
	TArray<TSharedPtr<FJsonValue>> ConvertContents(const TArray<FUnrealOpenCoderMessage>& Messages) const;

	/** Convert tool schemas to Gemini functionDeclarations */
	TSharedPtr<FJsonObject> ConvertToolSchemas(const TArray<TSharedPtr<FJsonObject>>& ToolSchemas) const;

	/** Reasoning effort → Gemini API string (LOW/MEDIUM/HIGH) */
	static FString ReasoningEffortToGeminiString(EUnrealOpenCoderReasoningEffort Effort);

	// HTTP handlers
	void HandleRequestProgress(FHttpRequestPtr Request, uint64 BytesSent, uint64 BytesReceived);
	void HandleRequestComplete(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bConnected);

	/** Process a single ndjson line from the streaming response */
	void ProcessResponseChunk(const FString& JsonLine);

	/** Extract parts from a Gemini candidates[0].content.parts array */
	void ProcessCandidateParts(const TArray<TSharedPtr<FJsonValue>>& Parts);

	void ExtractTokenUsage(const TSharedPtr<FJsonObject>& UsageMetadata);
	void FinalizeResponse();

	// Configuration
	FString ApiKey;
	FString ModelId;
	FString BaseUrl;     // empty = https://generativelanguage.googleapis.com
	int32 MaxTokens;
	int32 ThinkingBudgetTokens; // 0 = disabled
	EUnrealOpenCoderReasoningEffort ReasoningEffort;

	// Request state
	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> CurrentRequest;
	bool bRequestInFlight;
	bool bRequestCancelled;
	FString NdjsonLineBuffer;
	int32 LastBytesReceived;

	// Response accumulation
	FGuid CurrentMessageId;
	FString CurrentAssistantContent;
	FUnrealOpenCoderTokenUsage LastTokenUsage;

	// Pending tool calls from functionCall parts
	TArray<FUnrealOpenCoderToolCall> PendingToolCalls;

	// Delegates
	FOnUnrealOpenCoderStreamingText StreamingTextDelegate;
	FOnUnrealOpenCoderToolCallReceived ToolCallReceivedDelegate;
	FOnUnrealOpenCoderMessageAdded MessageCompleteDelegate;
	FOnUnrealOpenCoderRequestStarted RequestStartedDelegate;
	FOnUnrealOpenCoderRequestCompleted RequestCompletedDelegate;
	FOnUnrealOpenCoderErrorReceived ErrorReceivedDelegate;
	FOnUnrealOpenCoderTokenUsageUpdated TokenUsageUpdatedDelegate;
};
