using UnrealBuildTool;

// Spiel mit Client und Server zusammen – zum Entwickeln und Testen.
public class PortalisTarget : TargetRules
{
	public PortalisTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "PortalisCore", "PortalisGame" });
	}
}
