#include "UnrealOpenCoderUIModule.h"

#include "UnrealOpenCoderCoreModule.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/MessageDialog.h"
#include "Misc/Paths.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "FUnrealOpenCoderUIModule"

void FUnrealOpenCoderUIModule::StartupModule()
{
    UToolMenus::RegisterStartupCallback(
        FSimpleMulticastDelegate::FDelegate::CreateRaw(
            this,
            &FUnrealOpenCoderUIModule::RegisterMenus));

    UE_LOG(
        LogUnrealOpenCoder,
        Display,
        TEXT("Unreal OpenCoder Linux CLI launcher module started."));
}

void FUnrealOpenCoderUIModule::ShutdownModule()
{
    UToolMenus::UnRegisterStartupCallback(this);
    UToolMenus::UnregisterOwner(this);

    UE_LOG(
        LogUnrealOpenCoder,
        Display,
        TEXT("Unreal OpenCoder Linux CLI launcher module stopped."));
}

FUnrealOpenCoderUIModule& FUnrealOpenCoderUIModule::Get()
{
    return FModuleManager::LoadModuleChecked<FUnrealOpenCoderUIModule>(
        TEXT("UnrealOpenCoderUI"));
}

bool FUnrealOpenCoderUIModule::IsAvailable()
{
    return FModuleManager::Get().IsModuleLoaded(TEXT("UnrealOpenCoderUI"));
}

void FUnrealOpenCoderUIModule::RegisterMenus()
{
    FToolMenuOwnerScoped OwnerScoped(this);

    UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(
        TEXT("LevelEditor.MainMenu.Window"));
    if (Menu == nullptr)
    {
        return;
    }

    FToolMenuSection& Section = Menu->FindOrAddSection(TEXT("WindowLayout"));
    Section.AddEntry(
        FToolMenuEntry::InitMenuEntry(
            TEXT("OpenUnrealOpenCoderTerminal"),
            LOCTEXT("OpenUnrealOpenCoderLabel", "Unreal OpenCoder"),
            LOCTEXT(
                "OpenUnrealOpenCoderTooltip",
                "Open the OpenCode terminal UI connected to this Unreal Editor session."),
            FSlateIcon(),
            FUIAction(
                FExecuteAction::CreateRaw(
                    this,
                    &FUnrealOpenCoderUIModule::LaunchOpenCodeTerminal))));
}

void FUnrealOpenCoderUIModule::LaunchOpenCodeTerminal()
{
#if PLATFORM_LINUX
    const TSharedPtr<IPlugin> Plugin =
        IPluginManager::Get().FindPlugin(TEXT("UnrealOpenCoder"));

    if (!Plugin.IsValid())
    {
        FMessageDialog::Open(
            EAppMsgType::Ok,
            LOCTEXT(
                "PluginNotFound",
                "Unreal OpenCoder could not locate its installed plugin directory."));
        return;
    }

    const FString PluginDirectory =
        FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir());
    const FString ProjectDirectory =
        FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    const FString LauncherScript = FPaths::Combine(
        PluginDirectory,
        TEXT("Resources/Linux/launch-unreal-opencoder.sh"));

    if (!FPaths::FileExists(LauncherScript))
    {
        FMessageDialog::Open(
            EAppMsgType::Ok,
            FText::FromString(
                FString(TEXT("Unreal OpenCoder launcher is missing:\n")) +
                LauncherScript));
        return;
    }

    FString Arguments(TEXT("bash \""));
    Arguments += LauncherScript;
    Arguments += TEXT("\" \"");
    Arguments += ProjectDirectory;
    Arguments += TEXT("\" \"");
    Arguments += PluginDirectory;
    Arguments += TEXT("\"");

    uint32 ProcessId = 0;
    FProcHandle Process = FPlatformProcess::CreateProc(
        TEXT("/usr/bin/env"),
        *Arguments,
        true,
        false,
        false,
        &ProcessId,
        0,
        *ProjectDirectory,
        nullptr);

    if (!Process.IsValid())
    {
        FMessageDialog::Open(
            EAppMsgType::Ok,
            LOCTEXT(
                "TerminalLaunchFailed",
                "Unreal OpenCoder could not launch a Linux terminal. "
                "Install GNOME Terminal, Console, Ptyxis, Konsole, or x-terminal-emulator."));
        return;
    }

    FPlatformProcess::CloseProc(Process);

    UE_LOG(
        LogUnrealOpenCoder,
        Display,
        TEXT("Unreal OpenCoder launched the OpenCode terminal UI."));
#else
    FMessageDialog::Open(
        EAppMsgType::Ok,
        LOCTEXT(
            "LinuxOnly",
            "Unreal OpenCoder is configured as a Linux-only development plugin."));
#endif
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUnrealOpenCoderUIModule, UnrealOpenCoderUI)
