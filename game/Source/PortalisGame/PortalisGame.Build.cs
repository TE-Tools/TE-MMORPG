using UnrealBuildTool;

// Spielmodus und Spielercontroller; verbindet später alle Module.
public class PortalisGame : ModuleRules
{
	public PortalisGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PortalisCore",
			"InputCore",
			"EnhancedInput",
			"Json",
			"Niagara",
			"Mover",
			"RenderCore",
			"RHI",
			"Slate",
			"SlateCore",
			"MoviePlayer"   // Ladebildschirm (P2-9)
		});
	}
}
