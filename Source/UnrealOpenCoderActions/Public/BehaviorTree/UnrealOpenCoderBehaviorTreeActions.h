// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

/**
 * FUnrealOpenCoderBehaviorTreeActions
 *
 * Gameplay AI tools for creating and configuring Behavior Trees:
 *   - create_blackboard: Create Blackboard assets with typed keys
 *   - create_behavior_tree: Create Behavior Tree assets and assign Blackboards
 *   - inject_bt_nodes: Add Selectors, Sequences, Decorators, Services programmatically
 *   - configure_navmesh: Spawn NavMeshBoundsVolumes and trigger NavMesh builds
 *
 * Behavior Trees are Unreal's primary AI decision-making system. Combined with
 * the Blackboard (shared memory), they let the AI create NPC behavior patterns
 * like patrol → investigate → attack → flee.
 */
class UNREALOPENCODERACTIONS_API FUnrealOpenCoderBehaviorTreeActions : public IUnrealOpenCoderActionExecutor
{
public:
	FUnrealOpenCoderBehaviorTreeActions();
	virtual ~FUnrealOpenCoderBehaviorTreeActions();

	virtual FName GetActionName() const override;
	virtual FText GetDisplayName() const override;
	virtual EUnrealOpenCoderActionCategory GetCategory() const override;
	virtual EUnrealOpenCoderRiskLevel GetDefaultRiskLevel() const override;
	virtual FUnrealOpenCoderActionPlan PreviewAction(const TSharedRef<FJsonObject>& Params) override;
	virtual FUnrealOpenCoderActionResult ExecuteAction(const TSharedRef<FJsonObject>& Params) override;
	virtual bool CanUndo() const override;
	virtual bool UndoAction() override;
	virtual TArray<FString> GetSupportedToolNames() const override;
	virtual bool ValidateParams(const TSharedRef<FJsonObject>& Params, TArray<FString>& OutErrors) const override;

private:
	/** Create a Blackboard asset with typed keys (Bool, Int, Float, String, Vector, Object, Enum, Class). */
	FUnrealOpenCoderActionResult ExecuteCreateBlackboard(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);

	/** Create a Behavior Tree asset and optionally assign a Blackboard. */
	FUnrealOpenCoderActionResult ExecuteCreateBehaviorTree(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);

	/** Inject nodes into an existing BT (Selectors, Sequences, Tasks, Decorators, Services). */
	FUnrealOpenCoderActionResult ExecuteInjectBTNodes(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);

	/** Spawn a NavMeshBoundsVolume, scale to level, and trigger NavMesh rebuild. */
	FUnrealOpenCoderActionResult ExecuteConfigureNavMesh(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
};
