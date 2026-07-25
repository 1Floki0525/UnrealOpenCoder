// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderFileContextTracker.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "DirectoryWatcherModule.h"
#include "IDirectoryWatcher.h"

FUnrealOpenCoderFileContextTracker::FUnrealOpenCoderFileContextTracker()
{
}

FUnrealOpenCoderFileContextTracker::~FUnrealOpenCoderFileContextTracker()
{
	// Unregister all directory watchers
	if (bWatchersRegistered && FModuleManager::Get().IsModuleLoaded(TEXT("DirectoryWatcher")))
	{
		FDirectoryWatcherModule& WatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher"));
		IDirectoryWatcher* Watcher = WatcherModule.Get();
		if (Watcher)
		{
			for (auto& Pair : DirectoryWatcherHandles)
			{
				Watcher->UnregisterDirectoryChangedCallback_Handle(Pair.Key, Pair.Value);
			}
		}
	}
	DirectoryWatcherHandles.Empty();
}

void FUnrealOpenCoderFileContextTracker::Initialize(const FString& InProjectDirectory)
{
	ProjectDirectory = FPaths::ConvertRelativePathToFull(InProjectDirectory);
	TrackedFiles.Empty();
	RecentlyEditedByUnrealOpenCoder.Empty();
	DirectoryWatcherHandles.Empty();
	bWatchersRegistered = false;
}

void FUnrealOpenCoderFileContextTracker::OnFileReadByAI(const FString& RelativePath)
{
	const FString Normalized = FPaths::GetCleanFilename(RelativePath).IsEmpty()
		? RelativePath
		: RelativePath.Replace(TEXT("\\"), TEXT("/"));

	FUnrealOpenCoderTrackedFile& Entry = TrackedFiles.FindOrAdd(Normalized, FUnrealOpenCoderTrackedFile(Normalized));
	Entry.LastReadByAI = FDateTime::UtcNow();
	Entry.bIsStale = false;  // Fresh read — mark as current

	// Set up file system watcher for this file's directory
	RegisterFileWatcher(Normalized);
}

void FUnrealOpenCoderFileContextTracker::OnFileEditedByUnrealOpenCoder(const FString& RelativePath)
{
	const FString Normalized = RelativePath.Replace(TEXT("\\"), TEXT("/"));

	// Mark as edited by us — the watcher will see this change but shouldn't flag it stale
	RecentlyEditedByUnrealOpenCoder.Add(Normalized);

	FUnrealOpenCoderTrackedFile* Entry = TrackedFiles.Find(Normalized);
	if (Entry)
	{
		Entry->LastEditedByUnrealOpenCoder = FDateTime::UtcNow();
		Entry->bIsStale = false;  // We just wrote it — it's fresh
	}

	// Register watcher to track any subsequent user changes
	RegisterFileWatcher(Normalized);
}

TArray<FString> FUnrealOpenCoderFileContextTracker::GetAndClearStaleFiles()
{
	TArray<FString> StaleFiles;
	for (auto& Pair : TrackedFiles)
	{
		if (Pair.Value.bIsStale)
		{
			StaleFiles.Add(Pair.Key);
			Pair.Value.bIsStale = false;
		}
	}
	return StaleFiles;
}

FString FUnrealOpenCoderFileContextTracker::BuildStaleContextWarning()
{
	TArray<FString> StaleFiles = GetAndClearStaleFiles();
	if (StaleFiles.Num() == 0)
	{
		return FString();
	}

	FString Warning = TEXT("⚠️ STALE CONTEXT WARNING:\n");
	Warning += TEXT("The following files have been modified externally since you last read them.\n");
	Warning += TEXT("You MUST re-read them before making any edits to avoid applying changes to outdated content:\n");

	const FDateTime Now = FDateTime::UtcNow();
	for (const FString& FilePath : StaleFiles)
	{
		const FUnrealOpenCoderTrackedFile* Entry = TrackedFiles.Find(FilePath);
		FString TimeAgo;
		if (Entry && Entry->LastModifiedByUser != FDateTime::MinValue())
		{
			const FTimespan Delta = Now - Entry->LastModifiedByUser;
			if (Delta.GetTotalSeconds() < 60.0)
			{
				TimeAgo = FString::Printf(TEXT(" (modified %.0f seconds ago)"), Delta.GetTotalSeconds());
			}
			else if (Delta.GetTotalMinutes() < 60.0)
			{
				TimeAgo = FString::Printf(TEXT(" (modified %.0f minutes ago)"), Delta.GetTotalMinutes());
			}
			else
			{
				TimeAgo = FString::Printf(TEXT(" (modified %.1f hours ago)"), Delta.GetTotalHours());
			}
		}
		Warning += FString::Printf(TEXT("  - %s%s\n"), *FilePath, *TimeAgo);
	}

	return Warning;
}

bool FUnrealOpenCoderFileContextTracker::HasStaleFiles() const
{
	for (const auto& Pair : TrackedFiles)
	{
		if (Pair.Value.bIsStale)
		{
			return true;
		}
	}
	return false;
}

TArray<FString> FUnrealOpenCoderFileContextTracker::GetTrackedPaths() const
{
	TArray<FString> Paths;
	Paths.Reserve(TrackedFiles.Num());
	for (const auto& Pair : TrackedFiles)
	{
		Paths.Add(Pair.Key);
	}
	return Paths;
}

void FUnrealOpenCoderFileContextTracker::Reset()
{
	// Unregister watchers
	if (FModuleManager::Get().IsModuleLoaded(TEXT("DirectoryWatcher")))
	{
		FDirectoryWatcherModule& WatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher"));
		IDirectoryWatcher* Watcher = WatcherModule.Get();
		if (Watcher)
		{
			for (auto& Pair : DirectoryWatcherHandles)
			{
				Watcher->UnregisterDirectoryChangedCallback_Handle(Pair.Key, Pair.Value);
			}
		}
	}

	TrackedFiles.Empty();
	RecentlyEditedByUnrealOpenCoder.Empty();
	DirectoryWatcherHandles.Empty();
	bWatchersRegistered = false;
}

void FUnrealOpenCoderFileContextTracker::OnFileChangedExternally(const FString& AbsolutePath)
{
	const FString RelPath = ToRelative(AbsolutePath);

	// If this was a change we made ourselves, ignore it and clear the flag
	if (RecentlyEditedByUnrealOpenCoder.Contains(RelPath))
	{
		RecentlyEditedByUnrealOpenCoder.Remove(RelPath);
		return;
	}

	// Mark as stale if the AI has previously read this file
	FUnrealOpenCoderTrackedFile* Entry = TrackedFiles.Find(RelPath);
	if (Entry)
	{
		Entry->LastModifiedByUser = FDateTime::UtcNow();
		Entry->bIsStale = true;
		UE_LOG(LogTemp, Verbose, TEXT("UnrealOpenCoderFileContextTracker: File became stale: %s"), *RelPath);
	}
}

void FUnrealOpenCoderFileContextTracker::RegisterFileWatcher(const FString& RelativePath)
{
	if (!FModuleManager::Get().IsModuleLoaded(TEXT("DirectoryWatcher")))
	{
		return;
	}

	// Watch the parent directory (UE's watcher works at directory level)
	const FString AbsPath = ToAbsolute(RelativePath);
	const FString ParentDir = FPaths::GetPath(AbsPath);

	if (ParentDir.IsEmpty() || DirectoryWatcherHandles.Contains(ParentDir))
	{
		return;  // Already watching this directory
	}

	FDirectoryWatcherModule& WatcherModule = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>(TEXT("DirectoryWatcher"));
	IDirectoryWatcher* DirWatcher = WatcherModule.Get();
	if (!DirWatcher)
	{
		return;
	}

	auto Callback = IDirectoryWatcher::FDirectoryChanged::CreateLambda(
		[this](const TArray<FFileChangeData>& Changes)
		{
			for (const FFileChangeData& Change : Changes)
			{
				if (Change.Action == FFileChangeData::FCA_Modified)
				{
					OnFileChangedExternally(Change.Filename);
				}
			}
		}
	);

	FDelegateHandle Handle;
	DirWatcher->RegisterDirectoryChangedCallback_Handle(ParentDir, Callback, Handle, /*Flags=*/0);
	DirectoryWatcherHandles.Add(ParentDir, Handle);
	bWatchersRegistered = true;
}

FString FUnrealOpenCoderFileContextTracker::ToAbsolute(const FString& RelativePath) const
{
	return FPaths::Combine(ProjectDirectory, RelativePath);
}

FString FUnrealOpenCoderFileContextTracker::ToRelative(const FString& AbsolutePath) const
{
	FString Relative = AbsolutePath;
	if (Relative.StartsWith(ProjectDirectory))
	{
		Relative = Relative.Mid(ProjectDirectory.Len());
		if (Relative.StartsWith(TEXT("/")) || Relative.StartsWith(TEXT("\\")))
		{
			Relative = Relative.Mid(1);
		}
	}
	Relative.ReplaceInline(TEXT("\\"), TEXT("/"));
	return Relative;
}
