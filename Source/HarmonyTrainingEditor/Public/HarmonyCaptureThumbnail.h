// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * Feedback 1 F10 (Docs/Refinement/harmony-editor-mode-feedback-1-plan.md): the capture renders offscreen, so the panel's
 * capture card shows a small thumbnail of the latest finished frame instead of Movie Render Queue's window.
 *
 * The Harmony MRQ output offers each converted frame (any thread, from its conversion task); one frame per
 * CaptureThumbnailIntervalSeconds at most is kept, scaled down to CaptureThumbnailMaxSide on its longer side. A reader (the
 * card, on the game thread) compares GetCaptureThumbnailSerial with the serial it drew and copies the thumbnail when it
 * changed. ResetCaptureThumbnail (a new capture's start) drops it.
 */
namespace HarmonyTrainingEditor
{
	/** The longer side of a stored thumbnail, in pixels (the card draws it larger than its first 40 px; 128 keeps it sharp
	    at up to about 85 px under 150% scaling). */
	constexpr int32 CaptureThumbnailMaxSide = 128;
	/** At most one new thumbnail per this many seconds. */
	constexpr double CaptureThumbnailIntervalSeconds = 1.0;

	struct FCaptureThumbnail
	{
		/** Increases with every stored thumbnail; 0: none since the last reset. */
		int64 Serial = 0;
		int32 Width = 0;
		int32 Height = 0;
		/** Width x Height, row by row, BGRA (FColor), alpha 255. */
		TArray<FColor> Pixels;
	};

	/** The serial of the stored thumbnail (0: none). Any thread, no lock. */
	HARMONYTRAININGEDITOR_API int64 GetCaptureThumbnailSerial();

	/** A copy of the stored thumbnail; false (Out untouched) when there is none. Any thread. */
	HARMONYTRAININGEDITOR_API bool GetCaptureThumbnail(FCaptureThumbnail& Out);

	/** Drops the stored thumbnail and the throttle, so the next frame offered is kept (a new capture). */
	HARMONYTRAININGEDITOR_API void ResetCaptureThumbnail();

	/**
	 * Offers a finished frame of Width x Height BGRA pixels at NowSeconds (FPlatformTime::Seconds). Kept, scaled down, when
	 * no thumbnail is stored or the last was stored CaptureThumbnailIntervalSeconds ago or more; returns whether it was.
	 * Any thread.
	 */
	HARMONYTRAININGEDITOR_API bool OfferCaptureThumbnail(const FColor* Pixels, int32 Width, int32 Height, double NowSeconds);

	/** Box-filters Width x Height pixels down to fit MaxSide on the longer side (never up), keeping the aspect; alpha 255. */
	HARMONYTRAININGEDITOR_API void ScaleCaptureThumbnail(const FColor* Pixels, int32 Width, int32 Height, int32 MaxSide,
		int32& OutWidth, int32& OutHeight, TArray<FColor>& OutPixels);
}
