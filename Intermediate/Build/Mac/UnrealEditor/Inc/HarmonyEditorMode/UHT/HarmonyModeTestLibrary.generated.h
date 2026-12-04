// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyModeTestLibrary.h"

#ifdef HARMONYEDITORMODE_HarmonyModeTestLibrary_generated_h
#error "HarmonyModeTestLibrary.generated.h already included, missing '#pragma once' in HarmonyModeTestLibrary.h"
#endif
#define HARMONYEDITORMODE_HarmonyModeTestLibrary_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
class AActor;
class UActorComponent;
class UClass;
class UHarmonyCaptureBoundsComponent;
class UObject;
enum class EHarmonyStep : uint8;

// ********** Begin Class UHarmonyModeTestLibrary **************************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execCompareHarmonyCaptureFolders); \
	DECLARE_FUNCTION(execGetHarmonyModeRowProperty); \
	DECLARE_FUNCTION(execSetHarmonyModeRowProperty); \
	DECLARE_FUNCTION(execMoveHarmonyActorWithGizmo); \
	DECLARE_FUNCTION(execMoveHarmonyVolumeWithGizmo); \
	DECLARE_FUNCTION(execCaptureHarmonyTestEditorWindow); \
	DECLARE_FUNCTION(execGetHarmonyModeUndoTitle); \
	DECLARE_FUNCTION(execGetHarmonyModeEngineFrame); \
	DECLARE_FUNCTION(execRedoHarmonyModeEdit); \
	DECLARE_FUNCTION(execUndoHarmonyModeEdit); \
	DECLARE_FUNCTION(execActivateHarmonyTestEditorMode); \
	DECLARE_FUNCTION(execIsHarmonyTestEditorModeActive); \
	DECLARE_FUNCTION(execIsHarmonyTestComponentSelected); \
	DECLARE_FUNCTION(execSelectHarmonyTestComponent); \
	DECLARE_FUNCTION(execSelectHarmonyTestActor); \
	DECLARE_FUNCTION(execGetHarmonyModeLockInfo); \
	DECLARE_FUNCTION(execGetHarmonyModeTabInfo); \
	DECLARE_FUNCTION(execRunHarmonyModeMenuAction); \
	DECLARE_FUNCTION(execIsHarmonyModeMenuEntryShown); \
	DECLARE_FUNCTION(execHasHarmonyModeMenuEntry); \
	DECLARE_FUNCTION(execIsHarmonyModePanelEditable); \
	DECLARE_FUNCTION(execSetHarmonyModePanelInstancedClass); \
	DECLARE_FUNCTION(execSetHarmonyModePanelProperty); \
	DECLARE_FUNCTION(execGetHarmonyModePanelProperty); \
	DECLARE_FUNCTION(execMeasureHarmonyModeCannedState); \
	DECLARE_FUNCTION(execClearHarmonyModeStateOverride); \
	DECLARE_FUNCTION(execSetHarmonyModeStateOverrideJson); \
	DECLARE_FUNCTION(execGetHarmonyFixtureSettings); \
	DECLARE_FUNCTION(execSetHarmonyFixtureSettings); \
	DECLARE_FUNCTION(execRescanHarmonyFixtureContent); \
	DECLARE_FUNCTION(execMountHarmonyFixtureContent);


struct Z_Construct_UClass_UHarmonyModeTestLibrary_Statics;
HARMONYEDITORMODE_API UClass* Z_Construct_UClass_UHarmonyModeTestLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyModeTestLibrary_Statics; \
	friend HARMONYEDITORMODE_API UClass* ::Z_Construct_UClass_UHarmonyModeTestLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyModeTestLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyEditorMode"), Z_Construct_UClass_UHarmonyModeTestLibrary) \
	DECLARE_SERIALIZER(UHarmonyModeTestLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyModeTestLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyModeTestLibrary(UHarmonyModeTestLibrary&&) = delete; \
	UHarmonyModeTestLibrary(const UHarmonyModeTestLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyModeTestLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyModeTestLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyModeTestLibrary) \
	NO_API virtual ~UHarmonyModeTestLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_23_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h_26_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyModeTestLibrary;

// ********** End Class UHarmonyModeTestLibrary ****************************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyEditorMode_Public_HarmonyModeTestLibrary_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
