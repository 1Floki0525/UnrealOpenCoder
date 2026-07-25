// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderTransactionManager.h"
#include "UnrealOpenCoderCoreModule.h"

FUnrealOpenCoderTransactionManager::FUnrealOpenCoderTransactionManager() {}
FUnrealOpenCoderTransactionManager::~FUnrealOpenCoderTransactionManager() {}
void FUnrealOpenCoderTransactionManager::BeginUndoGroup(const FString& GroupName) { CurrentUndoGroup = GroupName; UndoGroupHistory.Add(GroupName); }
void FUnrealOpenCoderTransactionManager::EndUndoGroup() { CurrentUndoGroup.Empty(); }
void FUnrealOpenCoderTransactionManager::BeginTransaction(const FString& Description) { /* Stub: will use FScopedTransaction */ }
void FUnrealOpenCoderTransactionManager::EndTransaction() { /* Stub */ }
bool FUnrealOpenCoderTransactionManager::UndoLastGroup() { /* Stub */ return false; }
