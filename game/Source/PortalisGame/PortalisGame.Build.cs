using UnrealBuildTool;

// Spielmodus und Spielercontroller; verbindet später alle Module.
public class PortalisGame : ModuleRules
{
	public PortalisGame(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		bUseUnity = false; // jede Datei einzeln übersetzen: zwei Rechner fügen parallel Dateien hinzu, Namen in anonymen Namensräumen kollidieren sonst

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"PortalisCore",
			"InputCore",
			"EnhancedInput",
			"Json",
			"HTTP",         // Verbindung zum Portalis-Server (PortalisOnline)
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
