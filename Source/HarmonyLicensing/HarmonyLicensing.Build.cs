// Copyright Restless Pixels. All Rights Reserved.

using UnrealBuildTool;

// HarmonyLicensing: sign-in with the Restless Pixels portal, the per-PC licence cache, Ed25519 verification and the
// CheckLicence() gate that asset-making code calls. UncookedOnly: packaged games never load it or reach the portal.
public class HarmonyLicensing : ModuleRules
{
	public HarmonyLicensing(ReadOnlyTargetRules Target) : base(Target)
	{
		bUsePrecompiled = true;
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new[] { "CoreUObject", "Engine", "Projects", "HTTP", "Json", "Sockets" });
		AddEngineThirdPartyPrivateStaticDependencies(Target, "OpenSSL");

		// The development signing key (Docs/Dev/LicensingContract.md) is trusted only in builds made from source. The
		// release pipeline builds with HARMONY_RELEASE_BUILD=1, which drops it, and fails if the key is still present.
		bool bRelease = System.Environment.GetEnvironmentVariable("HARMONY_RELEASE_BUILD") == "1";
		PrivateDefinitions.Add("HARMONY_TRUST_DEV_KEY=" + (bRelease ? "0" : "1"));
		// Test hooks (Testing::FScopedLicenceOverride and the tests that use it) only in builds made from source, so a
		// release binary has no way to switch the gate off. Public: modules that use the override test the same macro.
		PublicDefinitions.Add("HARMONY_LICENCE_TEST_HOOKS=" + (bRelease ? "0" : "1"));
	}
}
