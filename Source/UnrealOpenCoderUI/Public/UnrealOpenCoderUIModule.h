#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FUnrealOpenCoderUIModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

    static FUnrealOpenCoderUIModule& Get();
    static bool IsAvailable();

private:
    void RegisterMenus();
    void LaunchOpenCodeTerminal();
};
