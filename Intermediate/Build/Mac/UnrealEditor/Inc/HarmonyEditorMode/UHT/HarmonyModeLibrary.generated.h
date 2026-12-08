// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyModeLibrary.h"

#ifdef HARMONYEDITORMODE_HarmonyModeLibrary_generated_h
#error "HarmonyModeLibrary.generated.h already included, missing '#pragma once' in HarmonyModeLibrary.h"
#endif
#define HARMONYEDITORMODE_HarmonyModeLibrary_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
class AHarmonyCaptureRig;
enum class EHarmonyModeDialogAnswer : uint8;
enum class EHarmonyStep : uint8;
struct FHarmonyCaptureState;

// ********** Begin Class UHarmonyModeLibrary ******************************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execIsHarmonyModeGalleryShown); \
	DECLARE_FUNCTION(execShowHarmonyModeGallery); \
	DECLARE_FUNCTION(execMeasureHarmonyModePanel); \
	DECLARE_FUNCTION(execCaptureHarmonyModePanel); \
	DECLARE_FUNCTION(execGetLastHarmonyModeConsequence); \
	DECLARE_FUNCTION(execGetHarmonyModeDialogAnswer); \
	DECLARE_FUNCTION(execSetHarmonyModeDialogAnswer); \
	DECLARE_FUNCTION(execDropHarmonyModeFolder); \
	DECLARE_FUNCTION(execRunHarmonyModeProgressAction); \
	DECLARE_FUNCTION(execRunHarmonyModeRowAction); \
	DECLARE_FUNCTION(execRunHarmonyModeFix); \
	DECLARE_FUNCTION(execRunHarmonyModeSecondaryAction); \
	DECLARE_FUNCTION(execRunHarmonyModePrimaryAction); \
	DECLARE_FUNCTION(execSetHarmonyModeRowExpanded); \
	DECLARE_FUNCTION(execGetHarmonyModeViewJson); \
	DECLARE_FUNCTION(execGetHarmonyModeState); \
	DECLARE_FUNCTION(execRefreshHarmonyMode); \
	DECLARE_FUNCTION(execCreateHarmonyModeRig); \
	DECLARE_FUNCTION(execGetHarmonyModeRig); \
	DECLARE_FUNCTION(execSetHarmonyModeRig); \
	DECLARE_FUNCTION(execGetHarmonyModeStep); \
	DECLARE_FUNCTION(execSetHarmonyModeStep); \
	DECLARE_FUNCTION(execIsHarmonyModeActive); \
	DECLARE_FUNCTION(execExitHarmonyMode); \
	DECLARE_FUNCTION(execEnterHarmonyMode);


struct Z_Construct_UClass_UHarmonyModeLibrary_Statics;
HARMONYEDITORMODE_API UClass* Z_Construct_UClass_UHarmonyModeLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyModeLibrary_Statics; \
	friend HARMONYEDITORMODE_API UClass* ::Z_Construct_UClass_UHarmonyModeLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyModeLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyEditorMode"), Z_Construct_UClass_UHarmonyModeLibrary) \
	DECLARE_SERIALIZER(UHarmonyModeLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyModeLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyModeLibrary(UHarmonyModeLibrary&&) = delete; \
	UHarmonyModeLibrary(const UHarmonyModeLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyModeLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyModeLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyModeLibrary) \
	NO_API virtual ~UHarmonyModeLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_32_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h_35_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyModeLibrary;

// ********** End Class UHarmonyModeLibrary ********************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeLibrary_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
