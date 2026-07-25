// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderTaskHistory.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

FUnrealOpenCoderTaskHistory::FUnrealOpenCoderTaskHistory()
{
}

FUnrealOpenCoderTaskHistory::~FUnrealOpenCoderTaskHistory()
{
}

bool FUnrealOpenCoderTaskHistory::Initialize()
{
	LoadFromDisk();
	bIsInitialized = true;
	return true;
}

FString FUnrealOpenCoderTaskHistory::GetHistoryFilePath()
{
	return FPaths::Combine(
		FPaths::ProjectSavedDir(),
		TEXT("UnrealOpenCoder"),
		TEXT("TaskHistory"),
		TEXT("task_history.json")
	);
}

void FUnrealOpenCoderTaskHistory::RecordTask(const FUnrealOpenCoderTaskHistoryItem& Item)
{
	// Check if item already exists (by TabId)
	for (int32 i = 0; i < HistoryItems.Num(); i++)
	{
		if (HistoryItems[i].TabId == Item.TabId)
		{
			HistoryItems[i] = Item;
			SaveToDisk();
			return;
		}
	}

	// New item — prepend (most recent first)
	HistoryItems.Insert(Item, 0);
	SaveToDisk();
}

void FUnrealOpenCoderTaskHistory::UpdateTask(const FString& TabId, const FUnrealOpenCoderTaskHistoryItem& UpdatedItem)
{
	for (FUnrealOpenCoderTaskHistoryItem& Item : HistoryItems)
	{
		if (Item.TabId == TabId)
		{
			Item = UpdatedItem;
			SaveToDisk();
			return;
		}
	}
}

void FUnrealOpenCoderTaskHistory::RemoveTask(const FString& TabId)
{
	HistoryItems.RemoveAll([&](const FUnrealOpenCoderTaskHistoryItem& Item) {
		return Item.TabId == TabId;
	});
	SaveToDisk();
}

void FUnrealOpenCoderTaskHistory::RenameTask(const FString& TabId, const FString& NewTitle)
{
	for (FUnrealOpenCoderTaskHistoryItem& Item : HistoryItems)
	{
		if (Item.TabId == TabId)
		{
			Item.Title = NewTitle;
			SaveToDisk();
			return;
		}
	}
}

TArray<FUnrealOpenCoderTaskHistoryItem> FUnrealOpenCoderTaskHistory::GetHistory() const
{
	return HistoryItems;
}

const FUnrealOpenCoderTaskHistoryItem* FUnrealOpenCoderTaskHistory::GetTask(const FString& TabId) const
{
	for (const FUnrealOpenCoderTaskHistoryItem& Item : HistoryItems)
	{
		if (Item.TabId == TabId)
		{
			return &Item;
		}
	}
	return nullptr;
}

void FUnrealOpenCoderTaskHistory::ClearHistory()
{
	HistoryItems.Empty();
	SaveToDisk();
}

FString FUnrealOpenCoderTaskHistory::ExportAsText() const
{
	FString Output;
	Output += FString::Printf(TEXT("UnrealOpenCoder Task History (%d sessions)\n"), HistoryItems.Num());
	Output += TEXT("==============================================\n\n");

	for (const FUnrealOpenCoderTaskHistoryItem& Item : HistoryItems)
	{
		Output += FString::Printf(TEXT("Task: %s\n"), *Item.Title);
		Output += FString::Printf(TEXT("  Created: %s\n"), *Item.CreatedAt.ToString());
		Output += FString::Printf(TEXT("  Messages: %d\n"), Item.MessageCount);
		Output += FString::Printf(TEXT("  Cost: $%.4f\n"), Item.TotalCostUSD);
		Output += FString::Printf(TEXT("  Tokens: %d in / %d out\n"),
			Item.TotalTokenUsage.InputTokens, Item.TotalTokenUsage.OutputTokens);
		if (!Item.FirstUserMessage.IsEmpty())
		{
			Output += FString::Printf(TEXT("  First message: %s\n"), *Item.FirstUserMessage.Left(100));
		}
		Output += TEXT("\n");
	}

	return Output;
}

void FUnrealOpenCoderTaskHistory::LoadFromDisk()
{
	HistoryItems.Empty();

	const FString FilePath = GetHistoryFilePath();
	if (!FPaths::FileExists(FilePath)) return;

	FString JsonContent;
	if (!FFileHelper::LoadFileToString(JsonContent, *FilePath)) return;

	TArray<TSharedPtr<FJsonValue>> ItemsArray;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonContent);
	if (!FJsonSerializer::Deserialize(Reader, ItemsArray)) return;

	for (const TSharedPtr<FJsonValue>& Val : ItemsArray)
	{
		const TSharedPtr<FJsonObject>* ObjPtr = nullptr;
		if (!Val->TryGetObject(ObjPtr)) continue;
		const TSharedPtr<FJsonObject>& Obj = *ObjPtr;

		FUnrealOpenCoderTaskHistoryItem Item;
		Obj->TryGetStringField(TEXT("tab_id"), Item.TabId);
		Obj->TryGetStringField(TEXT("title"), Item.Title);
		Obj->TryGetNumberField(TEXT("cost_usd"), Item.TotalCostUSD);
		Obj->TryGetNumberField(TEXT("message_count"), Item.MessageCount);
		Obj->TryGetStringField(TEXT("first_message"), Item.FirstUserMessage);
		Obj->TryGetStringField(TEXT("conversation_file"), Item.ConversationFilePath);
		Obj->TryGetStringField(TEXT("model_id"), Item.ModelId);

		// Status
		FString StatusStr;
		if (Obj->TryGetStringField(TEXT("status"), StatusStr))
		{
			if (StatusStr == TEXT("completed"))       Item.Status = EUnrealOpenCoderTaskStatus::Completed;
			else if (StatusStr == TEXT("interrupted")) Item.Status = EUnrealOpenCoderTaskStatus::Interrupted;
			else if (StatusStr == TEXT("errored"))     Item.Status = EUnrealOpenCoderTaskStatus::Errored;
			else                                      Item.Status = EUnrealOpenCoderTaskStatus::Active;
		}

		FString CreatedStr;
		if (Obj->TryGetStringField(TEXT("created_at"), CreatedStr))
		{
			FDateTime::ParseIso8601(*CreatedStr, Item.CreatedAt);
		}

		FString LastActiveStr;
		if (Obj->TryGetStringField(TEXT("last_active"), LastActiveStr))
		{
			FDateTime::ParseIso8601(*LastActiveStr, Item.LastActiveAt);
		}

		const TSharedPtr<FJsonObject>* UsageObj = nullptr;
		if (Obj->TryGetObjectField(TEXT("token_usage"), UsageObj))
		{
			(*UsageObj)->TryGetNumberField(TEXT("input"), Item.TotalTokenUsage.InputTokens);
			(*UsageObj)->TryGetNumberField(TEXT("output"), Item.TotalTokenUsage.OutputTokens);
		}

		if (!Item.TabId.IsEmpty())
		{
			HistoryItems.Add(Item);
		}
	}
}

void FUnrealOpenCoderTaskHistory::SaveToDisk() const
{
	const FString FilePath = GetHistoryFilePath();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);

	TArray<TSharedPtr<FJsonValue>> ItemsArray;
	for (const FUnrealOpenCoderTaskHistoryItem& Item : HistoryItems)
	{
		TSharedPtr<FJsonObject> Obj = MakeShared<FJsonObject>();
		Obj->SetStringField(TEXT("tab_id"), Item.TabId);
		Obj->SetStringField(TEXT("title"), Item.Title);
		Obj->SetNumberField(TEXT("cost_usd"), Item.TotalCostUSD);
		Obj->SetNumberField(TEXT("message_count"), Item.MessageCount);
		Obj->SetStringField(TEXT("first_message"), Item.FirstUserMessage.Left(200));
		Obj->SetStringField(TEXT("conversation_file"), Item.ConversationFilePath);
		Obj->SetStringField(TEXT("created_at"), Item.CreatedAt.ToIso8601());
		Obj->SetStringField(TEXT("last_active"), Item.LastActiveAt.ToIso8601());
		Obj->SetStringField(TEXT("model_id"), Item.ModelId);

		// Status
		FString StatusStr;
		switch (Item.Status)
		{
		case EUnrealOpenCoderTaskStatus::Completed:   StatusStr = TEXT("completed"); break;
		case EUnrealOpenCoderTaskStatus::Interrupted:  StatusStr = TEXT("interrupted"); break;
		case EUnrealOpenCoderTaskStatus::Errored:      StatusStr = TEXT("errored"); break;
		default:                                 StatusStr = TEXT("active"); break;
		}
		Obj->SetStringField(TEXT("status"), StatusStr);

		TSharedPtr<FJsonObject> UsageObj = MakeShared<FJsonObject>();
		UsageObj->SetNumberField(TEXT("input"), Item.TotalTokenUsage.InputTokens);
		UsageObj->SetNumberField(TEXT("output"), Item.TotalTokenUsage.OutputTokens);
		Obj->SetObjectField(TEXT("token_usage"), UsageObj);

		ItemsArray.Add(MakeShared<FJsonValueObject>(Obj));
	}

	FString JsonOutput;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&JsonOutput);
	FJsonSerializer::Serialize(ItemsArray, Writer);

	FFileHelper::SaveStringToFile(JsonOutput, *FilePath);
}
