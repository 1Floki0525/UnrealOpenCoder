// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderBackupManager.h"
#include "UnrealOpenCoderCoreModule.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"

FUnrealOpenCoderBackupManager::FUnrealOpenCoderBackupManager() {}
FUnrealOpenCoderBackupManager::~FUnrealOpenCoderBackupManager() {}

FString FUnrealOpenCoderBackupManager::GetBackupDirectory() const
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("UnrealOpenCoder"), TEXT("Backups"));
}

FString FUnrealOpenCoderBackupManager::BackupFile(const FString& FilePath)
{
	FString BackupDir = FPaths::Combine(GetBackupDirectory(), FDateTime::UtcNow().ToString());
	FString FileName = FPaths::GetCleanFilename(FilePath);
	FString BackupPath = FPaths::Combine(BackupDir, FileName);
	IFileManager::Get().MakeDirectory(*BackupDir, true);
	IFileManager::Get().Copy(*BackupPath, *FilePath);
	UE_LOG(LogUnrealOpenCoder, Log, TEXT("BackupManager: Backed up %s -> %s"), *FilePath, *BackupPath);
	return BackupPath;
}

TArray<FString> FUnrealOpenCoderBackupManager::BackupFiles(const TArray<FString>& FilePaths)
{
	TArray<FString> BackupPaths;
	for (const FString& Path : FilePaths) { BackupPaths.Add(BackupFile(Path)); }
	return BackupPaths;
}

bool FUnrealOpenCoderBackupManager::RestoreFile(const FString& BackupPath) { /* Stub */ return false; }
bool FUnrealOpenCoderBackupManager::RestoreUndoGroup(const FString& UndoGroupName) { /* Stub */ return false; }
void FUnrealOpenCoderBackupManager::PruneOldBackups() { /* Stub */ }
