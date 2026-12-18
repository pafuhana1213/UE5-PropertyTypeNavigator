// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PropertyTypeNavigatorSettings.generated.h"

/** Buttons and menu entries that jump to the type of a property value. These settings apply only to you. */
UCLASS(config=EditorPerProjectUserSettings, meta=(DisplayName="Property Type Navigator"))
class UPropertyTypeNavigatorSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Show Inline Button", ToolTip="Show the navigation button beside the value of an instanced object. When disabled, use the standard row and its right-side button."))
	bool bShowInlineButton = true;

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Show Row Button", ToolTip="Show the navigation button at the right edge of supported property rows."))
	bool bShowRowButton = true;

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Show Context Menu", ToolTip="Add Go to Definition to supported property row context menus."))
	bool bShowContextMenu = true;

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Include Class References", ToolTip="Include TSubclassOf and TSoftClassPtr properties in navigation."))
	bool bIncludeClassReferences = true;

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Auto Widen Right Column", ToolTip="Widen the right column when a row navigation button becomes visible. Already widened views retain their width until reopened."))
	bool bAutoWidenRightColumn = true;
};

/** Settings of Property Type Navigator that are shared by everyone working on this project. */
UCLASS(config=Editor, defaultconfig, meta=(DisplayName="Property Type Navigator"))
class UPropertyTypeNavigatorProjectSettings : public UDeveloperSettings
{
	GENERATED_BODY()
public:
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	UPROPERTY(EditAnywhere, config, Category="General", meta=(DisplayName="Packages Whose Defaults-Only Children Are Hidden", ToolTip="Inside rows that have the inline button, hide the children that cannot be edited on instances (EditDefaultsOnly) and are declared by classes in these packages, for example /Script/MyModule. Variables added in Blueprint subclasses are included unless they are Instance Editable. The children are also hidden in class defaults and data assets."))
	TArray<FName> HideDefaultsOnlyChildrenPackages;
};
