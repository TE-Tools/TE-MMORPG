using UnrealBuildTool;

// Werkzeuge nur für den Editor: Gelände, Wasser und Bepflanzung per Skript bauen.
// Wird über Python aufgerufen (unreal.PortalisWorldBuilder).
public class PortalisEditor : ModuleRules
{
	public PortalisEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PortalisCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"Landscape",
			"Foliage",
			"Water"
		});
	}
}
