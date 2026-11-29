using UnrealBuildTool;

// Editor – wird von der KI über Kommandozeile und Python-Skripte bedient.
public class PortalisEditorTarget : TargetRules
{
	public PortalisEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "PortalisCore", "PortalisGame", "PortalisEditor" });
	}
}
