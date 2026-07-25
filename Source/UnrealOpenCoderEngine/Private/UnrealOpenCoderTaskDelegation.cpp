// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderTaskDelegation.h"

FUnrealOpenCoderTaskDelegation::FUnrealOpenCoderTaskDelegation()
{
}

FUnrealOpenCoderTaskDelegation::~FUnrealOpenCoderTaskDelegation()
{
}

bool FUnrealOpenCoderTaskDelegation::CreateSubTask(
	const FString& ParentTabId,
	EUnrealOpenCoderAgentMode Mode,
	const FString& Message,
	const FString& InitialTodos,
	FUnrealOpenCoderSubTask& OutSubTask
)
{
	// Check nesting depth
	if (GetNestingDepth(ParentTabId) >= MaxNestingDepth)
	{
		UE_LOG(LogTemp, Warning, TEXT("UnrealOpenCoderTaskDelegation: Max nesting depth (%d) reached for tab %s"),
			MaxNestingDepth, *ParentTabId);
		return false;
	}

	// Check if parent already has an active child
	if (HasActiveChildTask(ParentTabId))
	{
		UE_LOG(LogTemp, Warning, TEXT("UnrealOpenCoderTaskDelegation: Tab %s already has an active child task"),
			*ParentTabId);
		return false;
	}

	// Create the sub-task record
	FUnrealOpenCoderSubTask NewSubTask;
	NewSubTask.ParentTabId = ParentTabId;
	NewSubTask.Mode = Mode;
	NewSubTask.Message = Message;
	NewSubTask.InitialTodos = InitialTodos;
	NewSubTask.Status = EUnrealOpenCoderSubTaskStatus::Pending;

	// The ChildTabId will be set by SUnrealOpenCoderMainPanel after creating the new tab
	// For now, leave it empty — it will be set via SetChildTabId()

	SubTasks.Add(NewSubTask);
	OutSubTask = NewSubTask;

	UE_LOG(LogTemp, Log, TEXT("UnrealOpenCoderTaskDelegation: Created sub-task %s for parent tab %s (mode: %d)"),
		*NewSubTask.SubTaskId, *ParentTabId, (int32)Mode);

	return true;
}

void FUnrealOpenCoderTaskDelegation::OnChildTaskCompleted(
	const FString& ChildTabId,
	bool bSuccess,
	const FString& ResultMessage
)
{
	// Find the sub-task associated with this child tab
	FString* SubTaskIdPtr = ChildTabToSubTaskMap.Find(ChildTabId);
	if (!SubTaskIdPtr)
	{
		UE_LOG(LogTemp, Warning, TEXT("UnrealOpenCoderTaskDelegation: No sub-task found for child tab %s"), *ChildTabId);
		return;
	}

	// Find and update the sub-task
	for (FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.SubTaskId == *SubTaskIdPtr)
		{
			SubTask.Status = bSuccess ? EUnrealOpenCoderSubTaskStatus::Completed : EUnrealOpenCoderSubTaskStatus::Failed;
			SubTask.ResultMessage = ResultMessage;
			SubTask.CompletedAt = FDateTime::UtcNow();

			// Remove from active child map
			ParentToActiveChildMap.Remove(SubTask.ParentTabId);

			UE_LOG(LogTemp, Log, TEXT("UnrealOpenCoderTaskDelegation: Sub-task %s completed (success=%d) for parent tab %s"),
				*SubTask.SubTaskId, bSuccess, *SubTask.ParentTabId);

			// Fire completion delegate
			OnSubTaskCompleted.ExecuteIfBound(SubTask.SubTaskId, bSuccess, ResultMessage);
			return;
		}
	}
}

void FUnrealOpenCoderTaskDelegation::CancelSubTask(const FString& SubTaskId)
{
	for (FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.SubTaskId == SubTaskId)
		{
			SubTask.Status = EUnrealOpenCoderSubTaskStatus::Cancelled;
			SubTask.CompletedAt = FDateTime::UtcNow();

			ParentToActiveChildMap.Remove(SubTask.ParentTabId);

			if (!SubTask.ChildTabId.IsEmpty())
			{
				ChildTabToSubTaskMap.Remove(SubTask.ChildTabId);
			}

			UE_LOG(LogTemp, Log, TEXT("UnrealOpenCoderTaskDelegation: Cancelled sub-task %s"), *SubTaskId);
			return;
		}
	}
}

const FUnrealOpenCoderSubTask* FUnrealOpenCoderTaskDelegation::GetSubTask(const FString& SubTaskId) const
{
	for (const FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.SubTaskId == SubTaskId)
		{
			return &SubTask;
		}
	}
	return nullptr;
}

TArray<FUnrealOpenCoderSubTask*> FUnrealOpenCoderTaskDelegation::GetActiveSubTasksForTab(const FString& ParentTabId)
{
	TArray<FUnrealOpenCoderSubTask*> Active;
	for (FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.ParentTabId == ParentTabId &&
			(SubTask.Status == EUnrealOpenCoderSubTaskStatus::Pending ||
			 SubTask.Status == EUnrealOpenCoderSubTaskStatus::Active))
		{
			Active.Add(&SubTask);
		}
	}
	return Active;
}

const FUnrealOpenCoderSubTask* FUnrealOpenCoderTaskDelegation::GetSubTaskByChildTab(const FString& ChildTabId) const
{
	const FString* SubTaskIdPtr = ChildTabToSubTaskMap.Find(ChildTabId);
	if (!SubTaskIdPtr) return nullptr;

	for (const FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.SubTaskId == *SubTaskIdPtr)
		{
			return &SubTask;
		}
	}
	return nullptr;
}

bool FUnrealOpenCoderTaskDelegation::SetChildTabId(const FString& SubTaskId, const FString& ChildTabId)
{
	for (FUnrealOpenCoderSubTask& SubTask : SubTasks)
	{
		if (SubTask.SubTaskId == SubTaskId)
		{
			SubTask.ChildTabId = ChildTabId;
			SubTask.Status = EUnrealOpenCoderSubTaskStatus::Active;

			ChildTabToSubTaskMap.Add(ChildTabId, SubTaskId);
			ParentToActiveChildMap.Add(SubTask.ParentTabId, ChildTabId);

			UE_LOG(LogTemp, Log, TEXT("UnrealOpenCoderTaskDelegation: Linked child tab %s to sub-task %s"),
				*ChildTabId, *SubTaskId);
			return true;
		}
	}
	return false;
}

bool FUnrealOpenCoderTaskDelegation::HasActiveChildTask(const FString& TabId) const
{
	return ParentToActiveChildMap.Contains(TabId);
}

int32 FUnrealOpenCoderTaskDelegation::GetNestingDepth(const FString& TabId) const
{
	// Walk up the parent chain
	int32 Depth = 0;
	FString CurrentTabId = TabId;

	while (Depth < MaxNestingDepth)
	{
		// Find if this tab is a child of some parent
		bool bFoundParent = false;
		for (const FUnrealOpenCoderSubTask& SubTask : SubTasks)
		{
			if (SubTask.ChildTabId == CurrentTabId)
			{
				CurrentTabId = SubTask.ParentTabId;
				Depth++;
				bFoundParent = true;
				break;
			}
		}
		if (!bFoundParent) break;
	}

	return Depth;
}
