#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FUnrealOpenCoderActionRouter;

class UNREALOPENCODERACTIONS_API FUnrealOpenCoderActionsModule final
    : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

    static FUnrealOpenCoderActionsModule& Get();
    static bool IsAvailable();

    TSharedPtr<FUnrealOpenCoderActionRouter> GetActionRouter() const;

private:
    TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter;
};
