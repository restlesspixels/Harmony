// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyCaptureFingerprint.h"

#ifdef HARMONYCAPTURE_HarmonyCaptureFingerprint_generated_h
#error "HarmonyCaptureFingerprint.generated.h already included, missing '#pragma once' in HarmonyCaptureFingerprint.h"
#endif
#define HARMONYCAPTURE_HarmonyCaptureFingerprint_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
struct FHarmonyCaptureFingerprint;

// ********** Begin ScriptStruct FHarmonyCaptureFingerprint ****************************************
struct Z_Construct_UScriptStruct_FHarmonyCaptureFingerprint_Statics;
HARMONYCAPTURE_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyCaptureFingerprint(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_21_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyCaptureFingerprint_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyCaptureFingerprint(ETypeConstructPhase::Inner); }


struct FHarmonyCaptureFingerprint;
// ********** End ScriptStruct FHarmonyCaptureFingerprint ******************************************

// ********** Begin Class UHarmonyCaptureFingerprintLibrary ****************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execHashTrainingSettings); \
	DECLARE_FUNCTION(execCaptureFingerprintFromJson); \
	DECLARE_FUNCTION(execCaptureFingerprintToJson); \
	DECLARE_FUNCTION(execCompareCaptureFingerprints); \
	DECLARE_FUNCTION(execDiffCaptureFingerprints);


struct Z_Construct_UClass_UHarmonyCaptureFingerprintLibrary_Statics;
HARMONYCAPTURE_API UClass* Z_Construct_UClass_UHarmonyCaptureFingerprintLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyCaptureFingerprintLibrary_Statics; \
	friend HARMONYCAPTURE_API UClass* ::Z_Construct_UClass_UHarmonyCaptureFingerprintLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyCaptureFingerprintLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyCapture"), Z_Construct_UClass_UHarmonyCaptureFingerprintLibrary) \
	DECLARE_SERIALIZER(UHarmonyCaptureFingerprintLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyCaptureFingerprintLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyCaptureFingerprintLibrary(UHarmonyCaptureFingerprintLibrary&&) = delete; \
	UHarmonyCaptureFingerprintLibrary(const UHarmonyCaptureFingerprintLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyCaptureFingerprintLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyCaptureFingerprintLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyCaptureFingerprintLibrary) \
	NO_API virtual ~UHarmonyCaptureFingerprintLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_75_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h_78_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyCaptureFingerprintLibrary;

// ********** End Class UHarmonyCaptureFingerprintLibrary ******************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyCaptureFingerprint_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
