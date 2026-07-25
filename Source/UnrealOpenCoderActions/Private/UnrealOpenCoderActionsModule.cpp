#include "UnrealOpenCoderActionsModule.h"

#include "UnrealOpenCoderActionRouter.h"
#include "UnrealOpenCoderCoreModule.h"

#include "Animation/UnrealOpenCoderAnimationActions.h"
#include "BehaviorTree/UnrealOpenCoderBehaviorTreeActions.h"
#include "Blueprint/UnrealOpenCoderBlueprintActions.h"
#include "Context/UnrealOpenCoderContextActions.h"
#include "Cpp/UnrealOpenCoderCppActions.h"
#include "DataTable/UnrealOpenCoderDataTableActions.h"
#include "Diagnostics/UnrealOpenCoderDiagnosticsActions.h"
#include "GAS/UnrealOpenCoderGASActions.h"
#include "Input/UnrealOpenCoderInputActions.h"
#include "Level/UnrealOpenCoderLevelActions.h"
#include "Material/UnrealOpenCoderMaterialActions.h"
#include "Mesh/UnrealOpenCoderMeshActions.h"
#include "PCG/UnrealOpenCoderPCGActions.h"
#include "PIE/UnrealOpenCoderPIEActions.h"
#include "Performance/UnrealOpenCoderPerformanceActions.h"
#include "Python/UnrealOpenCoderPythonActions.h"
#include "Sequencer/UnrealOpenCoderSequencerActions.h"
#include "Settings/UnrealOpenCoderSettingsActions.h"
#include "SourceControl/UnrealOpenCoderSourceControlActions.h"
#include "Validation/UnrealOpenCoderValidationActions.h"
#include "Viewport/UnrealOpenCoderViewportActions.h"
#include "Widget/UnrealOpenCoderWidgetActions.h"

void FUnrealOpenCoderActionsModule::StartupModule()
{
    ActionRouter = MakeShared<FUnrealOpenCoderActionRouter>();

    // Unreal OpenCoder is controlled by the OpenCode CLI. Every executor is
    // available to the active project session; model/provider settings belong
    // to OpenCode and do not gate editor capabilities.
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderBlueprintActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderMaterialActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderCppActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderMeshActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderLevelActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderSettingsActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderPerformanceActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderContextActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderSourceControlActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderInputActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderAnimationActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderWidgetActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderPCGActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderPythonActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderViewportActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderDataTableActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderDiagnosticsActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderBehaviorTreeActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderSequencerActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderPIEActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderValidationActions>());
    ActionRouter->RegisterExecutor(MakeShared<FUnrealOpenCoderGASActions>());

    UE_LOG(
        LogUnrealOpenCoder,
        Display,
        TEXT("Unreal OpenCoder registered its complete live-editor action surface."));
}

void FUnrealOpenCoderActionsModule::ShutdownModule()
{
    if (ActionRouter.IsValid())
    {
        ActionRouter->ClearExecutors();
        ActionRouter.Reset();
    }

    UE_LOG(
        LogUnrealOpenCoder,
        Display,
        TEXT("Unreal OpenCoder action surface stopped."));
}

FUnrealOpenCoderActionsModule& FUnrealOpenCoderActionsModule::Get()
{
    return FModuleManager::LoadModuleChecked<FUnrealOpenCoderActionsModule>(
        TEXT("UnrealOpenCoderActions"));
}

bool FUnrealOpenCoderActionsModule::IsAvailable()
{
    return FModuleManager::Get().IsModuleLoaded(TEXT("UnrealOpenCoderActions"));
}

TSharedPtr<FUnrealOpenCoderActionRouter>
FUnrealOpenCoderActionsModule::GetActionRouter() const
{
    return ActionRouter;
}

IMPLEMENT_MODULE(FUnrealOpenCoderActionsModule, UnrealOpenCoderActions)
