// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyStateMessage.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyStateMessage_generated_h
#error "HarmonyStateMessage.generated.h already included, missing '#pragma once' in HarmonyStateMessage.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyStateMessage_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS

// ********** Begin ScriptStruct FHarmonyStateMessage **********************************************
struct Z_Construct_UScriptStruct_FHarmonyStateMessage_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyStateMessage(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_74_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyStateMessage_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyStateMessage(ETypeConstructPhase::Inner); }


struct FHarmonyStateMessage;
// ********** End ScriptStruct FHarmonyStateMessage ************************************************

// ********** Begin Class UHarmonyStateTextLibrary *************************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execGetStateTextExtras); \
	DECLARE_FUNCTION(execGetStateText);


struct Z_Construct_UClass_UHarmonyStateTextLibrary_Statics;
HARMONYTRAININGEDITOR_API UClass* Z_Construct_UClass_UHarmonyStateTextLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyStateTextLibrary_Statics; \
	friend HARMONYTRAININGEDITOR_API UClass* ::Z_Construct_UClass_UHarmonyStateTextLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyStateTextLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyTrainingEditor"), Z_Construct_UClass_UHarmonyStateTextLibrary) \
	DECLARE_SERIALIZER(UHarmonyStateTextLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyStateTextLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyStateTextLibrary(UHarmonyStateTextLibrary&&) = delete; \
	UHarmonyStateTextLibrary(const UHarmonyStateTextLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyStateTextLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyStateTextLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyStateTextLibrary) \
	NO_API virtual ~UHarmonyStateTextLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_215_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h_218_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyStateTextLibrary;

// ********** End Class UHarmonyStateTextLibrary ***************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyStateMessage_h

// ********** Begin Enum EHarmonyCaptureJobKind ****************************************************
#define FOREACH_ENUM_EHARMONYCAPTUREJOBKIND(op) \
	op(EHarmonyCaptureJobKind::None) \
	op(EHarmonyCaptureJobKind::CaptureOnly) \
	op(EHarmonyCaptureJobKind::CaptureAndTrain) \
	op(EHarmonyCaptureJobKind::BakeVariants) \
	op(EHarmonyCaptureJobKind::RetrainFromLastCapture) \
	op(EHarmonyCaptureJobKind::CaptureTrainAndBake) \
	op(EHarmonyCaptureJobKind::ResumeTraining) \
	op(EHarmonyCaptureJobKind::TrainAddedViews) 

enum class EHarmonyCaptureJobKind : uint8;
template<> struct TIsUEnumClass<EHarmonyCaptureJobKind> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyCaptureJobKind>();
// ********** End Enum EHarmonyCaptureJobKind ******************************************************

// ********** Begin Enum EHarmonyMessageSeverity ***************************************************
#define FOREACH_ENUM_EHARMONYMESSAGESEVERITY(op) \
	op(EHarmonyMessageSeverity::Blocking) \
	op(EHarmonyMessageSeverity::AffectsResult) \
	op(EHarmonyMessageSeverity::Info) 

enum class EHarmonyMessageSeverity : uint8;
template<> struct TIsUEnumClass<EHarmonyMessageSeverity> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyMessageSeverity>();
// ********** End Enum EHarmonyMessageSeverity *****************************************************

// ********** Begin Enum EHarmonyStep **************************************************************
#define FOREACH_ENUM_EHARMONYSTEP(op) \
	op(EHarmonyStep::Setup) \
	op(EHarmonyStep::Capture) \
	op(EHarmonyStep::Generate) \
	op(EHarmonyStep::Preview) \
	op(EHarmonyStep::Export) 

enum class EHarmonyStep : uint8;
template<> struct TIsUEnumClass<EHarmonyStep> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYTRAININGEDITOR_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonyStep>();
// ********** End Enum EHarmonyStep ****************************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
