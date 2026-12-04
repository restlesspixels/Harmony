// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyTrainingEditorLibrary.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyTrainingEditorLibrary_generated_h
#error "HarmonyTrainingEditorLibrary.generated.h already included, missing '#pragma once' in HarmonyTrainingEditorLibrary.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyTrainingEditorLibrary_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
struct FHarmonyDatasetCheck;
struct FHarmonyVariantKey;

// ********** Begin ScriptStruct FHarmonyDatasetCheck **********************************************
struct Z_Construct_UScriptStruct_FHarmonyDatasetCheck_Statics;
HARMONYTRAININGEDITOR_API UScriptStruct* Z_Construct_UScriptStruct_FHarmonyDatasetCheck(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_18_GENERATED_BODY \
	friend struct ::Z_Construct_UScriptStruct_FHarmonyDatasetCheck_Statics; \
	UE_NODEBUG static UScriptStruct* StaticStruct() { return Z_Construct_UScriptStruct_FHarmonyDatasetCheck(ETypeConstructPhase::Inner); }


struct FHarmonyDatasetCheck;
// ********** End ScriptStruct FHarmonyDatasetCheck ************************************************

// ********** Begin Class UHarmonyTrainingEditorLibrary ********************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execRemoveAssetVariants); \
	DECLARE_FUNCTION(execClearLightingOutputs); \
	DECLARE_FUNCTION(execDescribeVariantOptions); \
	DECLARE_FUNCTION(execSetLightingProbeFromCache); \
	DECLARE_FUNCTION(execClearLightingProbe); \
	DECLARE_FUNCTION(execDecideVariantLightingProbe); \
	DECLARE_FUNCTION(execMeasureFloorReflection); \
	DECLARE_FUNCTION(execCaptureLightingProbe); \
	DECLARE_FUNCTION(execBakeVariantOptionDynamic); \
	DECLARE_FUNCTION(execRenderSplatViews); \
	DECLARE_FUNCTION(execTrainVariantDynamic); \
	DECLARE_FUNCTION(execEvaluateSplatOnCache); \
	DECLARE_FUNCTION(execResampleCacheInit); \
	DECLARE_FUNCTION(execExportAssetToPlyFiles); \
	DECLARE_FUNCTION(execExportVariantPly); \
	DECLARE_FUNCTION(execBakeVariantOption); \
	DECLARE_FUNCTION(execTrainVariant); \
	DECLARE_FUNCTION(execBuildVariantMasks); \
	DECLARE_FUNCTION(execCreateDatasetManifest); \
	DECLARE_FUNCTION(execCheckDatasetFolder); \
	DECLARE_FUNCTION(execListDatasetCaches); \
	DECLARE_FUNCTION(execRefineFromCaches); \
	DECLARE_FUNCTION(execExportAssetToPly); \
	DECLARE_FUNCTION(execTrainFromCache); \
	DECLARE_FUNCTION(execSetHarmonyImportSettings); \
	DECLARE_FUNCTION(execCompareAssetRawData); \
	DECLARE_FUNCTION(execRewritePly); \
	DECLARE_FUNCTION(execWriteAssetFromPly);


struct Z_Construct_UClass_UHarmonyTrainingEditorLibrary_Statics;
HARMONYTRAININGEDITOR_API UClass* Z_Construct_UClass_UHarmonyTrainingEditorLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyTrainingEditorLibrary_Statics; \
	friend HARMONYTRAININGEDITOR_API UClass* ::Z_Construct_UClass_UHarmonyTrainingEditorLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyTrainingEditorLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyTrainingEditor"), Z_Construct_UClass_UHarmonyTrainingEditorLibrary) \
	DECLARE_SERIALIZER(UHarmonyTrainingEditorLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyTrainingEditorLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyTrainingEditorLibrary(UHarmonyTrainingEditorLibrary&&) = delete; \
	UHarmonyTrainingEditorLibrary(const UHarmonyTrainingEditorLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyTrainingEditorLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyTrainingEditorLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyTrainingEditorLibrary) \
	NO_API virtual ~UHarmonyTrainingEditorLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_74_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h_77_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyTrainingEditorLibrary;

// ********** End Class UHarmonyTrainingEditorLibrary **********************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingEditorLibrary_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
