// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderAutoApprovalHandler.h"
#include "UnrealOpenCoderCoreModule.h"

FUnrealOpenCoderAutoApprovalHandler::FUnrealOpenCoderAutoApprovalHandler() {}

FUnrealOpenCoderAutoApprovalCheck FUnrealOpenCoderAutoApprovalHandler::CheckLimits(
	int32 MaxRequests,
	float MaxCost,
	float CurrentRequestCost)
{
	FUnrealOpenCoderAutoApprovalCheck Check;
	Check.CurrentRequestCount = RequestCountSinceReset;
	Check.CurrentCost = CostSinceReset;

	// Check request count limit
	if (MaxRequests > 0 && RequestCountSinceReset >= MaxRequests)
	{
		Check.bCanProceed = false;
		Check.bRequiresApproval = true;
		Check.ApprovalReason = FString::Printf(
			TEXT("Auto-approval limit reached: %d/%d consecutive requests.\n"
				 "Click 'Continue' to keep going or 'Stop' to cancel."),
			RequestCountSinceReset,
			MaxRequests);
		UE_LOG(LogUnrealOpenCoder, Log, TEXT("AutoApprovalHandler: Request limit reached (%d/%d)"),
			RequestCountSinceReset, MaxRequests);
		return Check;
	}

	// Check cost limit (with epsilon for float comparison)
	const float Epsilon = 0.0001f;
	if (MaxCost > 0.0f && CostSinceReset + CurrentRequestCost > MaxCost + Epsilon)
	{
		Check.bCanProceed = false;
		Check.bRequiresApproval = true;
		Check.ApprovalReason = FString::Printf(
			TEXT("Auto-approval cost limit reached: $%.4f/$%.2f spent.\n"
				 "Click 'Continue' to keep going or 'Stop' to cancel."),
			CostSinceReset + CurrentRequestCost,
			MaxCost);
		UE_LOG(LogUnrealOpenCoder, Log, TEXT("AutoApprovalHandler: Cost limit reached ($%.4f/$%.2f)"),
			CostSinceReset + CurrentRequestCost, MaxCost);
		return Check;
	}

	return Check;
}

void FUnrealOpenCoderAutoApprovalHandler::RecordBatch(float BatchCost)
{
	RequestCountSinceReset++;
	CostSinceReset += BatchCost;
}

void FUnrealOpenCoderAutoApprovalHandler::ResetBaseline()
{
	RequestCountSinceReset = 0;
	CostSinceReset = 0.0f;
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("AutoApprovalHandler: Baseline reset after user approval."));
}

void FUnrealOpenCoderAutoApprovalHandler::Reset()
{
	RequestCountSinceReset = 0;
	CostSinceReset = 0.0f;
}
