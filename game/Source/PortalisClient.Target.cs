using UnrealBuildTool;

// Reiner Client für die Spieler (ohne Servercode).
public class PortalisClientTarget : TargetRules
{
	public PortalisClientTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Client;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "PortalisCore", "PortalisGame" });
	}
}
