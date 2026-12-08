#pragma once

#include "CoreMinimal.h"

// 29 Nov 2026: a WebP encoder for the Export step's .glb textures (HarmonyTrainingEditor, HarmonyExportMesh.cpp: glTF's
// EXT_texture_webp). The engine has no WebP writer of its own; the FreeImage 3.18 DLL it ships (Binaries/ThirdParty/
// FreeImage) has libwebp linked in, loaded by hand as the SOG importer does (HarmonyFreeImage.cpp).
namespace Harmony::Editor
{
    // Encodes Width x Height pixels (row by row, top row first; alpha is dropped: the image is written as RGB) as a WebP
    // file. Quality 1..100 is lossy (libwebp's quality factor); 0 is lossless. False with OutError (a sentence) when FreeImage
    // is missing or cannot write WebP.
    HARMONYEDITOR_API bool EncodeWebP(const FColor* Pixels, int32 Width, int32 Height, int32 Quality, TArray<uint8>& OutBytes, FString& OutError);

    // Whether EncodeWebP can work in this editor (the FreeImage DLL loads and has a WebP writer).
    HARMONYEDITOR_API bool CanEncodeWebP();
}
