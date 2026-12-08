// Copyright Epic Games, Inc. All Rights Reserved.
/*===========================================================================
	Generated code exported from UnrealHeaderTool.
	DO NOT modify this manually! Edit the corresponding .h files instead!
===========================================================================*/

// IWYU pragma: private, include "HarmonyTrainingOptions.h"

#ifdef HARMONYCAPTURE_HarmonyTrainingOptions_generated_h
#error "HarmonyTrainingOptions.generated.h already included, missing '#pragma once' in HarmonyTrainingOptions.h"
#endif
#define HARMONYCAPTURE_HarmonyTrainingOptions_generated_h

#include "UObject/ObjectMacros.h"
#include "UObject/ReflectedTypeAccessors.h"
#include "Templates/IsUEnumClass.h"
#include "UObject/ScriptMacros.h"

PRAGMA_DISABLE_DEPRECATION_WARNINGS
class AHarmonyCaptureRig;
enum class EHarmonySplatBudgetSource : uint8;
struct FHarmonyCaptureJobSettings;

// ********** Begin Class UHarmonyTrainingOptionsLibrary *******************************************
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_RPC_WRAPPERS_NO_PURE_DECLS \
	DECLARE_FUNCTION(execSetRigSplatBudget); \
	DECLARE_FUNCTION(execMakeEffectiveTrainingOptionsJson); \
	DECLARE_FUNCTION(execClampSplatBudget); \
	DECLARE_FUNCTION(execGetSplatBudget); \
	DECLARE_FUNCTION(execRemoveTrainingOption); \
	DECLARE_FUNCTION(execSetTrainingOptionNumber); \
	DECLARE_FUNCTION(execGetTrainingOptionNumber);


struct Z_Construct_UClass_UHarmonyTrainingOptionsLibrary_Statics;
HARMONYCAPTURE_API UClass* Z_Construct_UClass_UHarmonyTrainingOptionsLibrary(ETypeConstructPhase);

#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_INCLASS_NO_PURE_DECLS \
private: \
	friend struct ::Z_Construct_UClass_UHarmonyTrainingOptionsLibrary_Statics; \
	friend HARMONYCAPTURE_API UClass* ::Z_Construct_UClass_UHarmonyTrainingOptionsLibrary(ETypeConstructPhase); \
public: \
	DECLARE_CLASS2(UHarmonyTrainingOptionsLibrary, UBlueprintFunctionLibrary, COMPILED_IN_FLAGS(0), CASTCLASS_None, TEXT("/Script/HarmonyCapture"), Z_Construct_UClass_UHarmonyTrainingOptionsLibrary) \
	DECLARE_SERIALIZER(UHarmonyTrainingOptionsLibrary)


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_ENHANCED_CONSTRUCTORS \
	/** Standard constructor, called after all reflected properties have been initialized */ \
	NO_API UHarmonyTrainingOptionsLibrary(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get()); \
	/** Deleted move- and copy-constructors, should never be used */ \
	UHarmonyTrainingOptionsLibrary(UHarmonyTrainingOptionsLibrary&&) = delete; \
	UHarmonyTrainingOptionsLibrary(const UHarmonyTrainingOptionsLibrary&) = delete; \
	DECLARE_VTABLE_PTR_HELPER_CTOR(NO_API, UHarmonyTrainingOptionsLibrary); \
	DEFINE_VTABLE_PTR_HELPER_CTOR_CALLER(UHarmonyTrainingOptionsLibrary); \
	DEFINE_DEFAULT_OBJECT_INITIALIZER_CONSTRUCTOR_CALL(UHarmonyTrainingOptionsLibrary) \
	NO_API virtual ~UHarmonyTrainingOptionsLibrary();


#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_42_PROLOG
#define FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_GENERATED_BODY \
PRAGMA_DISABLE_DEPRECATION_WARNINGS \
public: \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_RPC_WRAPPERS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_INCLASS_NO_PURE_DECLS \
	FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h_45_ENHANCED_CONSTRUCTORS \
private: \
PRAGMA_ENABLE_DEPRECATION_WARNINGS


class UHarmonyTrainingOptionsLibrary;

// ********** End Class UHarmonyTrainingOptionsLibrary *********************************************

#undef CURRENT_FILE_ID
#define CURRENT_FILE_ID FID_jellyfin_harmony_precompiled_work_5_9_Mac_pkg_HostProject_Plugins_Harmony_Source_HarmonyCapture_Public_HarmonyTrainingOptions_h

// ********** Begin Enum EHarmonySplatBudgetSource *************************************************
#define FOREACH_ENUM_EHARMONYSPLATBUDGETSOURCE(op) \
	op(EHarmonySplatBudgetSource::Default) \
	op(EHarmonySplatBudgetSource::Options) \
	op(EHarmonySplatBudgetSource::Setting) 

enum class EHarmonySplatBudgetSource : uint8;
template<> struct TIsUEnumClass<EHarmonySplatBudgetSource> { enum { Value = true }; };
template<> UE_NODEBUG HARMONYCAPTURE_NON_ATTRIBUTED_API UEnum* StaticEnum<EHarmonySplatBudgetSource>();
// ********** End Enum EHarmonySplatBudgetSource ***************************************************

PRAGMA_ENABLE_DEPRECATION_WARNINGS
