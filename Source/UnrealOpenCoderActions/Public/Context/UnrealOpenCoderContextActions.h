// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderInterfaces.h"

/**
 * Context-as-tools executor.
 *
 * Instead of front-loading the entire project context into the system prompt
 * (which can blow past token limits on large projects), this executor provides
 * on-demand tools that Claude calls to explore the project:
 *
 * - list_directory: List files/folders in a project-relative path
 * - search_assets: Search the asset registry by class, name, or path
 * - read_file_snippet: Read a section of a source file (with line range)
 *
 * These tools are always available regardless of security mode (read-only).
 */
class UNREALOPENCODERACTIONS_API FUnrealOpenCoderContextActions : public IUnrealOpenCoderActionExecutor
{
public:
    FUnrealOpenCoderContextActions();
    virtual ~FUnrealOpenCoderContextActions();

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
    FUnrealOpenCoderActionResult ExecuteListDirectory(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
    FUnrealOpenCoderActionResult ExecuteSearchAssets(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);
    FUnrealOpenCoderActionResult ExecuteReadFileSnippet(const TSharedRef<FJsonObject>& Params, FUnrealOpenCoderActionResult& Result);

    /** Validate that a path doesn't escape the project directory */
    bool IsPathSafe(const FString& RelativePath) const;
};
