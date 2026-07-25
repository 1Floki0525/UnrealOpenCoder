// Copyright UnrealOpenCoder. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UnrealOpenCoderTypes.h"

/**
 * Captures real-time editor context: selected actors, active level,
 * open editor windows, viewport camera. Injected into the system prompt
 * so Claude knows what the user is looking at.
 */
class UNREALOPENCODERENGINE_API FUnrealOpenCoderEditorContextCapture
{
public:
	FUnrealOpenCoderEditorContextCapture();
	~FUnrealOpenCoderEditorContextCapture();

	/** Build a snapshot of the current editor state */
	FUnrealOpenCoderEditorContext CaptureContext();

	/** Build a context string suitable for the system prompt */
	FString BuildContextString();
};
