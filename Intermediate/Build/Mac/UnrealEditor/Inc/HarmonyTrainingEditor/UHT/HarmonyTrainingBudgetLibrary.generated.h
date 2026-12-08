// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyTrainingBudgetLibrary.h"

#ifdef HARMONYTRAININGEDITOR_HarmonyTrainingBudgetLibrary_generated_h
#error "HarmonyTrainingBudgetLibrary.generated.h already included, missing '#pragma once' in HarmonyTrainingBudgetLibrary.h"
#endif
#define HARMONYTRAININGEDITOR_HarmonyTrainingBudgetLibrary_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
enum class EHarmonySplatBudgetSource : uint8;
struct FHarmonyCaptureJobSettings;

// ********** Begin Class UHarmonyTrainingBudgetLibrary ********************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execGetGraphicsMemoryBytes); \
	DECLARE_FUNCTION(execIsSplatBudgetUsed); \
	DECLARE_FUNCTION(execEstimateTrainingMemoryBytes); \
	DECLARE_FUNCTION(execResolveSplatBudget);


struct Z_Construct_UClass_UHarmonyTrainingBudgetLibrary_Statics;
HARMONYTRAININGEDITOR_API UClass* Z_Construct_UClass_UHarmonyTrainingBudgetLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyTrainingBudgetLibrary_Statics; \
	friend HARMONYTRAININGEDITOR_API UClass* ::Z_Construct_UClass_UHarmonyTrainingBudgetLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyTrainingBudgetLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyTrainingEditor"), Z_Construct_UClass_UHarmonyTrainingBudgetLibrary) \
	DECLARE_SERIALIZER(UHarmonyTrainingBudgetLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyTrainingBudgetLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyTrainingBudgetLibrary(UHarmonyTrainingBudgetLibrary&&) = delete; \
	UHarmonyTrainingBudgetLibrary(const UHarmonyTrainingBudgetLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyTrainingBudgetLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyTrainingBudgetLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyTrainingBudgetLibrary) \
	NO_API virtual ~UHarmonyTrainingBudgetLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_17_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h_20_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyTrainingBudgetLibrary;

// ********** End Class UHarmonyTrainingBudgetLibrary **********************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyTrainingEditor_Public_HarmonyTrainingBudgetLibrary_h

PRAGMA_ENABLE_DEPRECATION_WARNINGS
