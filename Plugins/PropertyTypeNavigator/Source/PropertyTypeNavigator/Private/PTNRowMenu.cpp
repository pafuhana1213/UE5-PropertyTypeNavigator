// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNRowMenu.h"
#include "PTNNavigation.h"
#include "PTNTargetResolver.h"
#include "PropertyTypeNavigatorSettings.h"
#include "DetailRowMenuContext.h"
#include "Framework/Commands/UIAction.h"
#include "PropertyHandle.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "PropertyTypeNavigator"
namespace UE::PropertyTypeNavigator
{
void PopulateRowContextMenu(UToolMenu* InMenu)
{
	if (InMenu == nullptr || !GetDefault<UPropertyTypeNavigatorSettings>()->bShowContextMenu) { return; }
	const UDetailRowMenuContext* Context = InMenu->FindContext<UDetailRowMenuContext>();
	if (Context == nullptr) { return; }
	TSharedPtr<IPropertyHandle> TargetHandle;
	FPTNTarget Target;
	for (const TSharedPtr<IPropertyHandle>& Handle : Context->PropertyHandles)
	{
		if (IsValidHandle(Handle) && IsSupportedProperty(Handle->GetProperty()))
		{
			TargetHandle = Handle;
			Target = ResolveTarget(Handle);
			break;
		}
	}
	if (!TargetHandle.IsValid() || !Target.IsValid()) { return; }
	FToolMenuSection& Section = InMenu->FindOrAddSection("Edit");
	Section.AddMenuEntry("JumpToTypeDefinition",
		FText::Format(LOCTEXT("JumpToTypeDefinitionMenuLabel", "Go to Definition of {0}"), Target.DisplayName),
		FText::GetEmpty(), Target.IsAssetTarget() ? GetAssetIcon() : GetSourceIcon(),
		FUIAction(FExecuteAction::CreateLambda([TargetHandle]() { ExecuteNavigation(TargetHandle); })));
}
}
#undef LOCTEXT_NAMESPACE
