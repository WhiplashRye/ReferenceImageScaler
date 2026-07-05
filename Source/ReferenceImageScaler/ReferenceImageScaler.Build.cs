using UnrealBuildTool;

public class ReferenceImageScaler : ModuleRules
{
	public ReferenceImageScaler(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"CoreUObject",
			"Engine",
			"Slate",
			"SlateCore",
			"UnrealEd",
			"ContentBrowser",
			"AssetTools",
			"LevelEditor",
			"ToolMenus",
			"InputCore",
			"AppFramework",
			"EditorFramework",
			"RenderCore",
			"RHI",
		});
	}
}
