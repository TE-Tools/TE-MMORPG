using UnrealBuildTool;

// Grundtypen, Logging, Hilfsfunktionen. Kennt kein anderes Portalis-Modul.
public class PortalisCore : ModuleRules
{
	public PortalisCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine"
		});
	}
}
