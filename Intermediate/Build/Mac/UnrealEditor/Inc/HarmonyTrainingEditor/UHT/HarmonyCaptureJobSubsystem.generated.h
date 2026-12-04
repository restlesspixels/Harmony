// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyCaptureJobSubsystem.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyCaptureJobSubsystem_generated_h
#error "HarmonyCaptureJobSubsystem.generated.h already included, missing '#pragma once' in HarmonyCaptureJobSubsystem.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyCaptureJobSubsystem_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
class AHarmonyCaptureRig;
enum class EHarmonyCaptureJobKind : uint8;
struct FHarmonyCaptureJobStatus;
struct FHarmonyStateMessage;
struct FHarmonyVariantKey;
struct FHarmonyVariantSetPlan;

// ********** Begin ScriptStruct FHarmonyCaptureJobStepInfo ****************************************
struct Z_Construct_UScriptStruct_FHarmonyCaptureJobStepInfo_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyCaptureJobStepInfo(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_55_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyCaptureJobStepInfo_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyCaptureJobStepInfo(ETypeConstructPhase::Inner); }


struct FHarmonyCaptureJobStepInfo;
// ********** End ScriptStruct FHarmonyCaptureJobStepInfo ******************************************

// ********** Begin ScriptStruct FHarmonyVariantKey ************************************************
struct Z_Construct_UScriptStruct_FHarmonyVariantKey_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyVariantKey(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_92_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyVariantKey_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyVariantKey(ETypeConstructPhase::Inner); }


struct FHarmonyVariantKey;
// ********** End ScriptStruct FHarmonyVariantKey **************************************************

// ********** Begin ScriptStruct FHarmonyCaptureJobStatus ******************************************
struct Z_Construct_UScriptStruct_FHarmonyCaptureJobStatus_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyCaptureJobStatus(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_129_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyCaptureJobStatus_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyCaptureJobStatus(ETypeConstructPhase::Inner); }


struct FHarmonyCaptureJobStatus;
// ********** End ScriptStruct FHarmonyCaptureJobStatus ********************************************

// ********** Begin ScriptStruct FHarmonyVariantSetPlan ********************************************
struct Z_Construct_UScriptStruct_FHarmonyVariantSetPlan_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyVariantSetPlan(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_262_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyVariantSetPlan_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyVariantSetPlan(ETypeConstructPhase::Inner); }


struct FHarmonyVariantSetPlan;
// ********** End ScriptStruct FHarmonyVariantSetPlan **********************************************

// ********** Begin Class UHarmonyCaptureJobSubsystem **********************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execOnTrainingFinished); \
	DECLARE_FUNCTION(execGetLastResult); \
	DECLARE_FUNCTION(execGetStatus); \
	DECLARE_FUNCTION(execIsBusy); \
	DECLARE_FUNCTION(execCancel); \
	DECLARE_FUNCTION(execGetVariantPlan); \
	DECLARE_FUNCTION(execResolveRigCacheRoot); \
	DECLARE_FUNCTION(execResolveCaptureOutputAsset); \
	DECLARE_FUNCTION(execFindLastOptionCapture); \
	DECLARE_FUNCTION(execFindLastBaseCapture); \
	DECLARE_FUNCTION(execGetJobStatus); \
	DECLARE_FUNCTION(execCheckStart); \
	DECLARE_FUNCTION(execResolveTrainingSource); \
	DECLARE_FUNCTION(execDiscardSavedTraining); \
	DECLARE_FUNCTION(execGetSavedTrainingDir); \
	DECLARE_FUNCTION(execTrainAddedViews); \
	DECLARE_FUNCTION(execResumeTraining); \
	DECLARE_FUNCTION(execBakeVariantOptions); \
	DECLARE_FUNCTION(execCaptureTrainAndBake); \
	DECLARE_FUNCTION(execRetrainFromLastCapture); \
	DECLARE_FUNCTION(execBakeVariants); \
	DECLARE_FUNCTION(execCaptureAndTrain); \
	DECLARE_FUNCTION(execCaptureOnly);


struct Z_Construct_UClass_UHarmonyCaptureJobSubsystem_Statics;
HARMONYTRAININGEDITOR_API UClass* Z_Construct_UClass_UHarmonyCaptureJobSubsystem(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyCaptureJobSubsystem_Statics; \
	friend HARMONYTRAININGEDITOR_API UClass* ::Z_Construct_UClass_UHarmonyCaptureJobSubsystem(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyCaptureJobSubsystem, UEditorSubsystem, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyTrainingEditor"), Z_Construct_UClass_UHarmonyCaptureJobSubsystem) \
	DECLARE_SERIALIZER(UHarmonyCaptureJobSubsystem)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyCaptureJobSubsystem(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyCaptureJobSubsystem(UHarmonyCaptureJobSubsystem&&) = delete; \
	UHarmonyCaptureJobSubsystem(const UHarmonyCaptureJobSubsystem&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyCaptureJobSubsystem); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyCaptureJobSubsystem); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyCaptureJobSubsystem) \
	NO_API virtual ~UHarmonyCaptureJobSubsystem();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_378_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h_381_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyCaptureJobSubsystem;

// ********** End Class UHarmonyCaptureJobSubsystem ************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyCaptureJobSubsystem_h

// ********** Begin Enum EHarmonyCaptureJobPhase ***************************************************
#define FOREACH_ENUM_EHARMONYCAPTUREJOBPHASE(op) \
	op(EHarmonyCaptureJobPhase::Idle) \
	op(EHarmonyCaptureJobPhase::Rendering) \
	op(EHarmonyCaptureJobPhase::AfterRender) \
	op(EHarmonyCaptureJobPhase::Training) \
	op(EHarmonyCaptureJobPhase::NextRender) \
	op(EHarmonyCaptureJobPhase::Baking) 

enum class EHarmonyCaptureJobPhase : uint8;
template<> struct TIsUEnumClass<EHarmonyCaptureJobPhase> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyCaptureJobPhase>();
// ********** End Enum EHarmonyCaptureJobPhase *****************************************************

// ********** Begin Enum EHarmonyVariantSetPlan ****************************************************
#define FOREACH_ENUM_EHARMONYVARIANTSETPLAN(op) \
	op(EHarmonyVariantSetPlan::Bake) \
	op(EHarmonyVariantSetPlan::FilteredOut) \
	op(EHarmonyVariantSetPlan::SkippedNoCurrentOption) 

enum class EHarmonyVariantSetPlan : uint8;
template<> struct TIsUEnumClass<EHarmonyVariantSetPlan> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyVariantSetPlan>();
// ********** End Enum EHarmonyVariantSetPlan ******************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
