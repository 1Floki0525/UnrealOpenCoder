// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderCoreModule.h"

DEFINE_LOG_CATEGORY(LogUnrealOpenCoder);

#define LOCTEXT_NAMESPACE "FUnrealOpenCoderCoreModule"

void FUnrealOpenCoderCoreModule::StartupModule()
{
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderCore module started."));
}

void FUnrealOpenCoderCoreModule::ShutdownModule()
{
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderCore module shut down."));
}

FUnrealOpenCoderCoreModule& FUnrealOpenCoderCoreModule::Get()
{
	return FModuleManager::LoadModuleChecked<FUnrealOpenCoderCoreModule>("UnrealOpenCoderCore");
}

bool FUnrealOpenCoderCoreModule::IsAvailable()
{
	return FModuleManager::Get().IsModuleLoaded("UnrealOpenCoderCore");
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealOpenCoderCoreModule, UnrealOpenCoderCore)
