// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderTypes.h"
#include "UnrealOpenCoderInterfaces.h"

/**
 * Routes tool calls from the AI to the appropriate action executor.
 */
class UNREALOPENCODERENGINE_API FUnrealOpenCoderActionRouter
{
public:
	FUnrealOpenCoderActionRouter();
	~FUnrealOpenCoderActionRouter();

	/** Register an action executor */
	void RegisterExecutor(TSharedRef<IUnrealOpenCoderActionExecutor> Executor);

	/** Clear all registered executors */
	void ClearExecutors();

	/** Route a tool call to the appropriate executor */
	FUnrealOpenCoderActionResult RouteToolCall(const FUnrealOpenCoderToolCall& ToolCall);

	/** Preview a tool call without executing */
	FUnrealOpenCoderActionPlan PreviewToolCall(const FUnrealOpenCoderToolCall& ToolCall);

	/** Get all registered executor names */
	TArray<FName> GetRegisteredExecutorNames() const;

	/** Get all registered tool names (keys of the executor map) */
	TArray<FString> GetRegisteredToolNames() const;

	/** Find executor by tool name */
	TSharedPtr<IUnrealOpenCoderActionExecutor> FindExecutorForTool(const FString& ToolName) const;

private:
	/** Map of tool name -> executor */
	TMap<FString, TSharedRef<IUnrealOpenCoderActionExecutor>> ExecutorMap;
};
