// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderLLMModule.h"
#include "UnrealOpenCoderCoreModule.h"

#define LOCTEXT_NAMESPACE "FUnrealOpenCoderLLMModule"

void FUnrealOpenCoderLLMModule::StartupModule()
{
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderLLM module started."));
}

void FUnrealOpenCoderLLMModule::ShutdownModule()
{
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("UnrealOpenCoderLLM module shut down."));
}

FUnrealOpenCoderLLMModule& FUnrealOpenCoderLLMModule::Get()
{
	return FModuleManager::LoadModuleChecked<FUnrealOpenCoderLLMModule>("UnrealOpenCoderLLM");
}

bool FUnrealOpenCoderLLMModule::IsAvailable()
{
	return FModuleManager::Get().IsModuleLoaded("UnrealOpenCoderLLM");
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealOpenCoderLLMModule, UnrealOpenCoderLLM)
