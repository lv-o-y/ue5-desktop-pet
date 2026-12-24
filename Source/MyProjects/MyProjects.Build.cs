// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class MyProjects : ModuleRules
{
	public MyProjects(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Niagara" , "UMG"});

		PrivateDependencyModuleNames.AddRange(new string[] {  });

		// Slate: needed by SWindow / FGenericWindow (window handle access)
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
