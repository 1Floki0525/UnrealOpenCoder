// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderEngineModule.h"
#include "UnrealOpenCoderCoreModule.h"

#define LOCTEXT_NAMESPACE "FUnrealOpenCoderEngineModule"

void FUnrealOpenCoderEngineModule::StartupModule() { UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderEngine module started.")); }
void FUnrealOpenCoderEngineModule::ShutdownModule() { UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderEngine module shut down.")); }
FUnrealOpenCoderEngineModule& FUnrealOpenCoderEngineModule::Get() { return FModuleManager::LoadModuleChecked<FUnrealOpenCoderEngineModule>("UnrealOpenCoderEngine"); }
bool FUnrealOpenCoderEngineModule::IsAvailable() { return FModuleManager::Get().IsModuleLoaded("UnrealOpenCoderEngine"); }

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealOpenCoderEngineModule, UnrealOpenCoderEngine)
