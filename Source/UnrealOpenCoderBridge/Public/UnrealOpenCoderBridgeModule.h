#pragma once

#include "CoreMinimal.h"
#include "HttpResultCallback.h"
#include "HttpRouteHandle.h"
#include "Modules/ModuleManager.h"

class IHttpRouter;
struct FHttpServerRequest;

class FUnrealOpenCoderBridgeModule final : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;

private:
    bool HandleHealth(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    bool HandleEditorState(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    bool HandleToolCatalog(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    bool HandlePreviewAction(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    bool HandleExecuteAction(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    bool HandleUndoAction(
        const FHttpServerRequest& Request,
        const FHttpResultCallback& OnComplete) const;

    uint32 Port = 32123;
    TSharedPtr<IHttpRouter> Router;
    FHttpRouteHandle HealthRoute;
    FHttpRouteHandle EditorStateRoute;
    FHttpRouteHandle ToolCatalogRoute;
    FHttpRouteHandle PreviewActionRoute;
    FHttpRouteHandle ExecuteActionRoute;
    FHttpRouteHandle UndoActionRoute;
};
