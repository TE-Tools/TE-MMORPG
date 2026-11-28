using UnrealBuildTool;

// Zonenserver ohne Grafik (Dedicated Server), später vor allem für Linux.
public class PortalisServerTarget : TargetRules
{
	public PortalisServerTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Server;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "PortalisCore", "PortalisGame" });
	}
}
