// Copyright UnrealOpenCoder. All Rights Reserved.

#include "UnrealOpenCoderSSEParser.h"
#include "UnrealOpenCoderCoreModule.h"
#include "Serialization/JsonSerializer.h"

FUnrealOpenCoderSSEParser::FUnrealOpenCoderSSEParser()
{
}

FUnrealOpenCoderSSEParser::~FUnrealOpenCoderSSEParser()
{
}

void FUnrealOpenCoderSSEParser::Reset()
{
	LineBuffer.Empty();
	CurrentEventType.Empty();
	CurrentData.Empty();
}

void FUnrealOpenCoderSSEParser::ProcessChunk(const FString& RawData, TArray<FUnrealOpenCoderSSEEvent>& OutEvents)
{
	// Append to existing buffer
	LineBuffer += RawData;

	// Process complete lines
	FString RemainingBuffer;
	FString Line;

	while (LineBuffer.Split(TEXT("\n"), &Line, &RemainingBuffer))
	{
		Line.TrimEndInline();
		ProcessLine(Line, OutEvents);
		LineBuffer = RemainingBuffer;
	}
}

void FUnrealOpenCoderSSEParser::ProcessLine(const FString& Line, TArray<FUnrealOpenCoderSSEEvent>& OutEvents)
{
	if (Line.IsEmpty())
	{
		// Empty line = end of event, flush
		FlushCurrentEvent(OutEvents);
		return;
	}

	if (Line.StartsWith(TEXT("event:")))
	{
		CurrentEventType = Line.Mid(6).TrimStartAndEnd();
	}
	else if (Line.StartsWith(TEXT("data:")))
	{
		FString DataValue = Line.Mid(5).TrimStartAndEnd();
		if (!CurrentData.IsEmpty())
		{
			CurrentData += TEXT("\n");
		}
		CurrentData += DataValue;
	}
	else if (Line.StartsWith(TEXT(":")))
	{
		// Comment line, ignore (SSE spec)
	}
}

void FUnrealOpenCoderSSEParser::FlushCurrentEvent(TArray<FUnrealOpenCoderSSEEvent>& OutEvents)
{
	if (CurrentData.IsEmpty() && CurrentEventType.IsEmpty())
	{
		return;
	}

	FUnrealOpenCoderSSEEvent Event = ParseEvent(CurrentEventType, CurrentData);
	OutEvents.Add(Event);

	CurrentEventType.Empty();
	CurrentData.Empty();
}

FUnrealOpenCoderSSEEvent FUnrealOpenCoderSSEParser::ParseEvent(const FString& EventType, const FString& DataPayload)
{
	FUnrealOpenCoderSSEEvent Event;
	Event.Type = StringToEventType(EventType);
	Event.RawData = DataPayload;

	// Try to parse JSON
	if (!DataPayload.IsEmpty())
	{
		TSharedPtr<FJsonObject> JsonObj;
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(DataPayload);
		if (FJsonSerializer::Deserialize(Reader, JsonObj) && JsonObj.IsValid())
		{
			Event.JsonData = JsonObj;

			// Extract content block index if present
			if (JsonObj->HasField(TEXT("index")))
			{
				Event.ContentBlockIndex = JsonObj->GetIntegerField(TEXT("index"));
			}
		}
	}

	return Event;
}

EUnrealOpenCoderSSEEventType FUnrealOpenCoderSSEParser::StringToEventType(const FString& EventTypeString)
{
	if (EventTypeString == TEXT("message_start")) return EUnrealOpenCoderSSEEventType::MessageStart;
	if (EventTypeString == TEXT("content_block_start")) return EUnrealOpenCoderSSEEventType::ContentBlockStart;
	if (EventTypeString == TEXT("content_block_delta")) return EUnrealOpenCoderSSEEventType::ContentBlockDelta;
	if (EventTypeString == TEXT("content_block_stop")) return EUnrealOpenCoderSSEEventType::ContentBlockStop;
	if (EventTypeString == TEXT("message_delta")) return EUnrealOpenCoderSSEEventType::MessageDelta;
	if (EventTypeString == TEXT("message_stop")) return EUnrealOpenCoderSSEEventType::MessageStop;
	if (EventTypeString == TEXT("ping")) return EUnrealOpenCoderSSEEventType::Ping;
	if (EventTypeString == TEXT("error")) return EUnrealOpenCoderSSEEventType::Error;
	return EUnrealOpenCoderSSEEventType::Unknown;
}
