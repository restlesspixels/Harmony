// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyTrainingDatasetCache.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyTrainingDatasetCache_generated_h
#error "HarmonyTrainingDatasetCache.generated.h already included, missing '#pragma once' in HarmonyTrainingDatasetCache.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyTrainingDatasetCache_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS

// ********** Begin ScriptStruct FHarmonyPruneDecision *********************************************
struct Z_Construct_UScriptStruct_FHarmonyPruneDecision_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyPruneDecision(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingDatasetCache_h_37_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyPruneDecision_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyPruneDecision(ETypeConstructPhase::Inner); }


struct FHarmonyPruneDecision;
// ********** End ScriptStruct FHarmonyPruneDecision ***********************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingDatasetCache_h

// ********** Begin Enum EHarmonyPruneFate *********************************************************
#define FOREACH_ENUM_EHARMONYPRUNEFATE(op) \
	op(EHarmonyPruneFate::Protected) \
	op(EHarmonyPruneFate::KeptByLimit) \
	op(EHarmonyPruneFate::Delete) 

enum class EHarmonyPruneFate : uint8;
template<> struct TIsUEnumClass<EHarmonyPruneFate> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyPruneFate>();
// ********** End Enum EHarmonyPruneFate ***********************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
