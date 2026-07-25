#include "UnrealOpenCoderBridgeModule.h"

#include "UnrealOpenCoderActionRouter.h"
#include "UnrealOpenCoderActionsModule.h"
#include "UnrealOpenCoderInterfaces.h"
#include "UnrealOpenCoderTypes.h"

#include "Containers/StringConv.h"
#include "Editor.h"
#include "Engine/World.h"
#include "HttpPath.h"
#include "HttpServerConstants.h"
#include "HttpServerModule.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "IHttpRouter.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/EngineVersion.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

DEFINE_LOG_CATEGORY_STATIC(LogUnrealOpenCoderBridge, Log, All);

namespace
{
    constexpr uint32 DefaultBridgePort = 32123;

    uint32 ResolveBridgePort()
    {
        int32 ParsedPort = static_cast<int32>(DefaultBridgePort);
        FParse::Value(
            FCommandLine::Get(),
            TEXT("UnrealOpenCoderPort="),
            ParsedPort);

        if (ParsedPort <= 0 || ParsedPort > 65535)
        {
            return DefaultBridgePort;
        }

        return static_cast<uint32>(ParsedPort);
    }

    TArray<TSharedPtr<FJsonValue>> StringsToJson(
        const TArray<FString>& Values)
    {
        TArray<TSharedPtr<FJsonValue>> JsonValues;
        JsonValues.Reserve(Values.Num());

        for (const FString& Value : Values)
        {
            JsonValues.Add(MakeShared<FJsonValueString>(Value));
        }

        return JsonValues;
    }

    FString RiskName(EUnrealOpenCoderRiskLevel Risk)
    {
        switch (Risk)
        {
        case EUnrealOpenCoderRiskLevel::Low:
            return TEXT("low");
        case EUnrealOpenCoderRiskLevel::Medium:
            return TEXT("medium");
        case EUnrealOpenCoderRiskLevel::High:
            return TEXT("high");
        case EUnrealOpenCoderRiskLevel::Critical:
            return TEXT("critical");
        default:
            return TEXT("unknown");
        }
    }

    FString CategoryName(EUnrealOpenCoderActionCategory Category)
    {
        switch (Category)
        {
        case EUnrealOpenCoderActionCategory::Blueprint:
            return TEXT("blueprint");
        case EUnrealOpenCoderActionCategory::Cpp:
            return TEXT("cpp");
        case EUnrealOpenCoderActionCategory::Material:
            return TEXT("material");
        case EUnrealOpenCoderActionCategory::Mesh:
            return TEXT("mesh");
        case EUnrealOpenCoderActionCategory::Texture:
            return TEXT("texture");
        case EUnrealOpenCoderActionCategory::Audio:
            return TEXT("audio");
        case EUnrealOpenCoderActionCategory::Animation:
            return TEXT("animation");
        case EUnrealOpenCoderActionCategory::Level:
            return TEXT("level");
        case EUnrealOpenCoderActionCategory::Settings:
            return TEXT("settings");
        case EUnrealOpenCoderActionCategory::Build:
            return TEXT("build");
        case EUnrealOpenCoderActionCategory::Performance:
            return TEXT("performance");
        case EUnrealOpenCoderActionCategory::SourceControl:
            return TEXT("source_control");
        case EUnrealOpenCoderActionCategory::FileSystem:
            return TEXT("file_system");
        case EUnrealOpenCoderActionCategory::General:
        default:
            return TEXT("general");
        }
    }

    TUniquePtr<FHttpServerResponse> MakeJsonResponse(
        const TSharedRef<FJsonObject>& Object,
        EHttpServerResponseCodes Code = EHttpServerResponseCodes::Ok)
    {
        FString Body;
        const TSharedRef<TJsonWriter<>> Writer =
            TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Object, Writer);

        TUniquePtr<FHttpServerResponse> Response =
            FHttpServerResponse::Create(
                Body,
                TEXT("application/json; charset=utf-8"));
        Response->Code = Code;
        Response->Headers.Add(
            TEXT("Cache-Control"),
            TArray<FString>{TEXT("no-store")});
        return Response;
    }

    TUniquePtr<FHttpServerResponse> MakeErrorResponse(
        const FString& Error,
        EHttpServerResponseCodes Code =
            EHttpServerResponseCodes::BadRequest)
    {
        TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
        Json->SetBoolField(TEXT("ok"), false);
        Json->SetBoolField(TEXT("success"), false);
        Json->SetStringField(TEXT("error"), Error);
        return MakeJsonResponse(Json, Code);
    }

    bool ParseJsonBody(
        const FHttpServerRequest& Request,
        TSharedPtr<FJsonObject>& OutObject,
        FString& OutError)
    {
        if (Request.Body.Num() == 0)
        {
            OutObject = MakeShared<FJsonObject>();
            return true;
        }

        const FUTF8ToTCHAR Converter(
            reinterpret_cast<const ANSICHAR*>(Request.Body.GetData()),
            Request.Body.Num());
        const FString Body(Converter.Length(), Converter.Get());

        const TSharedRef<TJsonReader<>> Reader =
            TJsonReaderFactory<>::Create(Body);

        if (!FJsonSerializer::Deserialize(Reader, OutObject) ||
            !OutObject.IsValid())
        {
            OutError = TEXT("Request body must be a valid JSON object.");
            return false;
        }

        return true;
    }

    bool ParseActionRequest(
        const FHttpServerRequest& Request,
        FString& OutToolName,
        TSharedPtr<FJsonObject>& OutParams,
        FString& OutError)
    {
        TSharedPtr<FJsonObject> Body;
        if (!ParseJsonBody(Request, Body, OutError))
        {
            return false;
        }

        if (!Body->TryGetStringField(TEXT("tool_name"), OutToolName) ||
            OutToolName.IsEmpty())
        {
            OutError = TEXT("tool_name is required.");
            return false;
        }

        const TSharedPtr<FJsonObject>* Params = nullptr;
        if (Body->TryGetObjectField(TEXT("params"), Params) &&
            Params != nullptr &&
            Params->IsValid())
        {
            OutParams = *Params;
        }
        else
        {
            OutParams = MakeShared<FJsonObject>();
        }

        return true;
    }

    TSharedRef<FJsonObject> ActionResultToJson(
        const FUnrealOpenCoderActionResult& Result)
    {
        TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
        Json->SetBoolField(TEXT("ok"), Result.bSuccess);
        Json->SetBoolField(TEXT("success"), Result.bSuccess);
        Json->SetStringField(
            TEXT("action_id"),
            Result.ActionId.ToString(EGuidFormats::DigitsWithHyphens));
        Json->SetStringField(TEXT("result_message"), Result.ResultMessage);
        Json->SetArrayField(TEXT("errors"), StringsToJson(Result.Errors));
        Json->SetArrayField(TEXT("warnings"), StringsToJson(Result.Warnings));
        Json->SetArrayField(
            TEXT("modified_paths"),
            StringsToJson(Result.ModifiedPaths));
        Json->SetArrayField(
            TEXT("modified_assets"),
            StringsToJson(Result.ModifiedAssets));
        Json->SetArrayField(
            TEXT("backup_paths"),
            StringsToJson(Result.BackupPaths));
        Json->SetNumberField(
            TEXT("execution_time_seconds"),
            Result.ExecutionTimeSeconds);
        return Json;
    }

    TSharedRef<FJsonObject> ActionPlanToJson(
        const FUnrealOpenCoderActionPlan& Plan)
    {
        TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
        Json->SetBoolField(TEXT("ok"), true);
        Json->SetStringField(
            TEXT("plan_id"),
            Plan.PlanId.ToString(EGuidFormats::DigitsWithHyphens));
        Json->SetStringField(TEXT("summary"), Plan.Summary);
        Json->SetStringField(
            TEXT("max_risk_level"),
            RiskName(Plan.MaxRiskLevel));
        Json->SetStringField(TEXT("undo_group_name"), Plan.UndoGroupName);

        TArray<TSharedPtr<FJsonValue>> Actions;
        Actions.Reserve(Plan.Actions.Num());

        for (const FUnrealOpenCoderAction& Action : Plan.Actions)
        {
            TSharedRef<FJsonObject> ActionJson = MakeShared<FJsonObject>();
            ActionJson->SetStringField(
                TEXT("action_id"),
                Action.ActionId.ToString(EGuidFormats::DigitsWithHyphens));
            ActionJson->SetStringField(
                TEXT("description"),
                Action.Description);
            ActionJson->SetStringField(
                TEXT("risk_level"),
                RiskName(Action.RiskLevel));
            ActionJson->SetStringField(
                TEXT("category"),
                CategoryName(Action.Category));
            ActionJson->SetArrayField(
                TEXT("affected_paths"),
                StringsToJson(Action.AffectedPaths));
            ActionJson->SetArrayField(
                TEXT("affected_assets"),
                StringsToJson(Action.AffectedAssets));
            Actions.Add(MakeShared<FJsonValueObject>(ActionJson));
        }

        Json->SetArrayField(TEXT("actions"), Actions);
        return Json;
    }

    TSharedPtr<FUnrealOpenCoderActionRouter> GetRouter()
    {
        return FUnrealOpenCoderActionsModule::Get().GetActionRouter();
    }
}

void FUnrealOpenCoderBridgeModule::StartupModule()
{
    Port = ResolveBridgePort();

    // Loading the action module here guarantees that the complete executor
    // registry exists before OpenCode requests the tool catalog.
    FUnrealOpenCoderActionsModule::Get();

    FHttpServerModule& HttpServerModule = FHttpServerModule::Get();
    Router = HttpServerModule.GetHttpRouter(Port, true);

    if (!Router.IsValid())
    {
        UE_LOG(
            LogUnrealOpenCoderBridge,
            Error,
            TEXT("Unable to create the Unreal OpenCoder HTTP router."));
        return;
    }

    HealthRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/health")),
        EHttpServerRequestVerbs::VERB_GET,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandleHealth));

    EditorStateRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/editor-state")),
        EHttpServerRequestVerbs::VERB_GET,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandleEditorState));

    ToolCatalogRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/tools")),
        EHttpServerRequestVerbs::VERB_GET,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandleToolCatalog));

    PreviewActionRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/actions/preview")),
        EHttpServerRequestVerbs::VERB_POST,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandlePreviewAction));

    ExecuteActionRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/actions/execute")),
        EHttpServerRequestVerbs::VERB_POST,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandleExecuteAction));

    UndoActionRoute = Router->BindRoute(
        FHttpPath(TEXT("/unreal-opencoder/v1/actions/undo")),
        EHttpServerRequestVerbs::VERB_POST,
        FHttpRequestHandler::CreateRaw(
            this,
            &FUnrealOpenCoderBridgeModule::HandleUndoAction));

    HttpServerModule.StartAllListeners();

    UE_LOG(
        LogUnrealOpenCoderBridge,
        Display,
        TEXT("Unreal OpenCoder full-stack editor bridge started."));
}

void FUnrealOpenCoderBridgeModule::ShutdownModule()
{
    if (Router.IsValid())
    {
        if (HealthRoute.IsValid())
        {
            Router->UnbindRoute(HealthRoute);
            HealthRoute.Reset();
        }
        if (EditorStateRoute.IsValid())
        {
            Router->UnbindRoute(EditorStateRoute);
            EditorStateRoute.Reset();
        }
        if (ToolCatalogRoute.IsValid())
        {
            Router->UnbindRoute(ToolCatalogRoute);
            ToolCatalogRoute.Reset();
        }
        if (PreviewActionRoute.IsValid())
        {
            Router->UnbindRoute(PreviewActionRoute);
            PreviewActionRoute.Reset();
        }
        if (ExecuteActionRoute.IsValid())
        {
            Router->UnbindRoute(ExecuteActionRoute);
            ExecuteActionRoute.Reset();
        }
        if (UndoActionRoute.IsValid())
        {
            Router->UnbindRoute(UndoActionRoute);
            UndoActionRoute.Reset();
        }
    }

    Router.Reset();
}

bool FUnrealOpenCoderBridgeModule::HandleHealth(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    const TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter = GetRouter();

    TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
    Json->SetBoolField(TEXT("ok"), ActionRouter.IsValid());
    Json->SetStringField(TEXT("service"), TEXT("Unreal OpenCoder"));
    Json->SetStringField(TEXT("bridge_version"), TEXT("0.3.0"));
    Json->SetNumberField(TEXT("port"), Port);
    Json->SetStringField(
        TEXT("engine_version"),
        FEngineVersion::Current().ToString());
    Json->SetStringField(TEXT("project_name"), FApp::GetProjectName());
    Json->SetStringField(
        TEXT("project_file"),
        FPaths::ConvertRelativePathToFull(
            FPaths::GetProjectFilePath()));
    Json->SetNumberField(
        TEXT("registered_tool_count"),
        ActionRouter.IsValid()
            ? ActionRouter->GetRegisteredToolNames().Num()
            : 0);
    Json->SetBoolField(TEXT("full_project_access"), true);
    Json->SetBoolField(TEXT("provider_managed_by_opencode"), true);

    OnComplete(MakeJsonResponse(Json));
    return true;
}

bool FUnrealOpenCoderBridgeModule::HandleEditorState(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    UWorld* EditorWorld = nullptr;
    if (GEditor != nullptr)
    {
        EditorWorld = GEditor->GetEditorWorldContext().World();
    }

    TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
    Json->SetBoolField(TEXT("ok"), true);
    Json->SetStringField(TEXT("project_name"), FApp::GetProjectName());
    Json->SetStringField(
        TEXT("project_file"),
        FPaths::ConvertRelativePathToFull(
            FPaths::GetProjectFilePath()));
    Json->SetStringField(
        TEXT("project_directory"),
        FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()));
    Json->SetStringField(
        TEXT("engine_version"),
        FEngineVersion::Current().ToString());
    Json->SetBoolField(
        TEXT("is_pie_running"),
        GEditor != nullptr && GEditor->PlayWorld != nullptr);
    Json->SetNumberField(
        TEXT("selected_actor_count"),
        GEditor != nullptr ? GEditor->GetSelectedActorCount() : 0);

    if (EditorWorld != nullptr)
    {
        Json->SetStringField(TEXT("world_name"), EditorWorld->GetName());
        Json->SetStringField(TEXT("map_name"), EditorWorld->GetMapName());
    }
    else
    {
        Json->SetStringField(TEXT("world_name"), TEXT(""));
        Json->SetStringField(TEXT("map_name"), TEXT(""));
    }

    OnComplete(MakeJsonResponse(Json));
    return true;
}

bool FUnrealOpenCoderBridgeModule::HandleToolCatalog(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    const TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter = GetRouter();
    if (!ActionRouter.IsValid())
    {
        OnComplete(MakeErrorResponse(
            TEXT("The Unreal editor action router is not initialized."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    TArray<FString> ToolNames =
        ActionRouter->GetRegisteredToolNames();
    ToolNames.Sort();

    TArray<TSharedPtr<FJsonValue>> Tools;
    Tools.Reserve(ToolNames.Num());

    for (const FString& ToolName : ToolNames)
    {
        const TSharedPtr<IUnrealOpenCoderActionExecutor> Executor =
            ActionRouter->FindExecutorForTool(ToolName);
        if (!Executor.IsValid())
        {
            continue;
        }

        TSharedRef<FJsonObject> Tool = MakeShared<FJsonObject>();
        Tool->SetStringField(TEXT("name"), ToolName);
        Tool->SetStringField(
            TEXT("executor"),
            Executor->GetActionName().ToString());
        Tool->SetStringField(
            TEXT("display_name"),
            Executor->GetDisplayName().ToString());
        Tool->SetStringField(
            TEXT("category"),
            CategoryName(Executor->GetCategory()));
        Tool->SetStringField(
            TEXT("default_risk_level"),
            RiskName(Executor->GetDefaultRiskLevel()));
        Tool->SetBoolField(TEXT("can_undo"), Executor->CanUndo());
        Tools.Add(MakeShared<FJsonValueObject>(Tool));
    }

    TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
    Json->SetBoolField(TEXT("ok"), true);
    Json->SetNumberField(TEXT("tool_count"), Tools.Num());
    Json->SetArrayField(TEXT("tools"), Tools);

    OnComplete(MakeJsonResponse(Json));
    return true;
}

bool FUnrealOpenCoderBridgeModule::HandlePreviewAction(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    if (!IsInGameThread())
    {
        OnComplete(MakeErrorResponse(
            TEXT("Unreal editor actions must execute on the game thread."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    FString ToolName;
    FString Error;
    TSharedPtr<FJsonObject> Params;
    if (!ParseActionRequest(
            Request,
            ToolName,
            Params,
            Error))
    {
        OnComplete(MakeErrorResponse(Error));
        return true;
    }

    const TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter = GetRouter();
    if (!ActionRouter.IsValid())
    {
        OnComplete(MakeErrorResponse(
            TEXT("The Unreal editor action router is not initialized."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    FUnrealOpenCoderToolCall ToolCall;
    ToolCall.ToolUseId = FGuid::NewGuid().ToString();
    ToolCall.ToolName = ToolName;
    ToolCall.InputParams = Params;

    const FUnrealOpenCoderActionPlan Plan =
        ActionRouter->PreviewToolCall(ToolCall);

    OnComplete(MakeJsonResponse(ActionPlanToJson(Plan)));
    return true;
}

bool FUnrealOpenCoderBridgeModule::HandleExecuteAction(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    if (!IsInGameThread())
    {
        OnComplete(MakeErrorResponse(
            TEXT("Unreal editor actions must execute on the game thread."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    FString ToolName;
    FString Error;
    TSharedPtr<FJsonObject> Params;
    if (!ParseActionRequest(
            Request,
            ToolName,
            Params,
            Error))
    {
        OnComplete(MakeErrorResponse(Error));
        return true;
    }

    const TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter = GetRouter();
    if (!ActionRouter.IsValid())
    {
        OnComplete(MakeErrorResponse(
            TEXT("The Unreal editor action router is not initialized."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    FUnrealOpenCoderToolCall ToolCall;
    ToolCall.ToolUseId = FGuid::NewGuid().ToString();
    ToolCall.ToolName = ToolName;
    ToolCall.InputParams = Params;

    const FUnrealOpenCoderActionResult Result =
        ActionRouter->RouteToolCall(ToolCall);

    OnComplete(MakeJsonResponse(
        ActionResultToJson(Result),
        Result.bSuccess
            ? EHttpServerResponseCodes::Ok
            : EHttpServerResponseCodes::BadRequest));
    return true;
}

bool FUnrealOpenCoderBridgeModule::HandleUndoAction(
    const FHttpServerRequest& Request,
    const FHttpResultCallback& OnComplete) const
{
    if (!IsInGameThread())
    {
        OnComplete(MakeErrorResponse(
            TEXT("Unreal editor actions must execute on the game thread."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    FString ToolName;
    FString Error;
    TSharedPtr<FJsonObject> Params;
    if (!ParseActionRequest(
            Request,
            ToolName,
            Params,
            Error))
    {
        OnComplete(MakeErrorResponse(Error));
        return true;
    }

    const TSharedPtr<FUnrealOpenCoderActionRouter> ActionRouter = GetRouter();
    if (!ActionRouter.IsValid())
    {
        OnComplete(MakeErrorResponse(
            TEXT("The Unreal editor action router is not initialized."),
            EHttpServerResponseCodes::ServiceUnavail));
        return true;
    }

    const TSharedPtr<IUnrealOpenCoderActionExecutor> Executor =
        ActionRouter->FindExecutorForTool(ToolName);

    if (!Executor.IsValid())
    {
        OnComplete(MakeErrorResponse(
            FString::Printf(
                TEXT("No executor is registered for tool '%s'."),
                *ToolName)));
        return true;
    }

    if (!Executor->CanUndo())
    {
        OnComplete(MakeErrorResponse(
            FString::Printf(
                TEXT("Tool '%s' does not support executor-level undo."),
                *ToolName)));
        return true;
    }

    const bool bSuccess = Executor->UndoAction();

    TSharedRef<FJsonObject> Json = MakeShared<FJsonObject>();
    Json->SetBoolField(TEXT("ok"), bSuccess);
    Json->SetBoolField(TEXT("success"), bSuccess);
    Json->SetStringField(TEXT("tool_name"), ToolName);
    Json->SetStringField(
        TEXT("result_message"),
        bSuccess
            ? TEXT("The executor undid its most recent supported action.")
            : TEXT("The executor could not undo its most recent action."));

    OnComplete(MakeJsonResponse(
        Json,
        bSuccess
            ? EHttpServerResponseCodes::Ok
            : EHttpServerResponseCodes::BadRequest));
    return true;
}

IMPLEMENT_MODULE(FUnrealOpenCoderBridgeModule, UnrealOpenCoderBridge)
