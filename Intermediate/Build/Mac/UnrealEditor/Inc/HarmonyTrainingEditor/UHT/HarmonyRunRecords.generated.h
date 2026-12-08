// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyRunRecords.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyRunRecords_generated_h
#error "HarmonyRunRecords.generated.h already included, missing '#pragma once' in HarmonyRunRecords.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyRunRecords_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS

// ********** Begin ScriptStruct FHarmonyRunRecordStep *********************************************
struct Z_Construct_UScriptStruct_FHarmonyRunRecordStep_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyRunRecordStep(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyRunRecords_h_44_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyRunRecordStep_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyRunRecordStep(ETypeConstructPhase::Inner); }


struct FHarmonyRunRecordStep;
// ********** End ScriptStruct FHarmonyRunRecordStep ***********************************************

// ********** Begin ScriptStruct FHarmonyRunRecord *************************************************
struct Z_Construct_UScriptStruct_FHarmonyRunRecord_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyRunRecord(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyRunRecords_h_76_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyRunRecord_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyRunRecord(ETypeConstructPhase::Inner); }


struct FHarmonyRunRecord;
// ********** End ScriptStruct FHarmonyRunRecord ***************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyRunRecords_h

// ********** Begin Enum EHarmonyRunState **********************************************************
#define FOREACH_ENUM_EHARMONYRUNSTATE(op) \
	op(EHarmonyRunState::Running) \
	op(EHarmonyRunState::Ok) \
	op(EHarmonyRunState::Failed) \
	op(EHarmonyRunState::Cancelled) 

enum class EHarmonyRunState : uint8;
template<> struct TIsUEnumClass<EHarmonyRunState> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyRunState>();
// ********** End Enum EHarmonyRunState ************************************************************

// ********** Begin Enum EHarmonyJobStepState ******************************************************
#define FOREACH_ENUM_EHARMONYJOBSTEPSTATE(op) \
	op(EHarmonyJobStepState::Pending) \
	op(EHarmonyJobStepState::Running) \
	op(EHarmonyJobStepState::Done) \
	op(EHarmonyJobStepState::Failed) \
	op(EHarmonyJobStepState::Skipped) 

enum class EHarmonyJobStepState : uint8;
template<> struct TIsUEnumClass<EHarmonyJobStepState> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyJobStepState>();
// ********** End Enum EHarmonyJobStepState ********************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
