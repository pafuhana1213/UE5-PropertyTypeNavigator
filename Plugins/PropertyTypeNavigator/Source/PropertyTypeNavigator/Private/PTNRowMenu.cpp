// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNRowMenu.h"
#include "PTNNavigation.h"
#include "PTNSettings.h"
#include "PTNTargetResolver.h"
#include "DetailRowMenuContext.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "PropertyHandle.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "PropertyTypeNavigator"
namespace UE::PTN
{
namespace
{
// Handle of the row the menu was opened on, or null when the row itself is not supported. For a row that has children,
// the engine passes only the handles of its descendants, so the row is found through the parent of the first one.
TSharedPtr<IPropertyHandle> FindRowHandle(const TArray<TSharedPtr<IPropertyHandle>>& Handles, bool bHasChildren)
{
	if (Handles.IsEmpty() || !Handles[0].IsValid() || !Handles[0]->IsValidHandle()) { return nullptr; }
	TSharedPtr<IPropertyHandle> Handle = Handles[0];
	if (bHasChildren)
	{
		// Skip the nodes between a value and its members, which have no property. A category is a row of its own, so stop there.
		do
		{
			Handle = Handle->GetParentHandle();
		}
		while (Handle.IsValid() && Handle->IsValidHandle() && !Handle->IsCategoryHandle() && Handle->GetProperty() == nullptr);
	}
	return IsValidHandle(Handle) && IsSupportedProperty(Handle->GetProperty()) ? Handle : nullptr;
}

void AddNavigationEntry(FMenuBuilder& MenuBuilder, UToolMenu* InMenu)
{
	const UDetailRowMenuContext* Context = InMenu != nullptr ? InMenu->FindContext<UDetailRowMenuContext>() : nullptr;
	if (Context == nullptr) { return; }
	// The engine adds this entry only to rows that have children.
	const FToolMenuSection* ExpansionSection = InMenu->FindSection("Expansion");
	const bool bHasChildren = ExpansionSection != nullptr && ExpansionSection->FindEntry("CollapseAll") != nullptr;
	const TSharedPtr<IPropertyHandle> Handle = FindRowHandle(Context->PropertyHandles, bHasChildren);
	if (!Handle.IsValid()) { return; }
	const FPTNTarget Target = ResolveTarget(Handle);
	if (!Target.IsValid()) { return; }
	MenuBuilder.AddMenuEntry(
		FText::Format(LOCTEXT("JumpToTypeDefinitionMenuLabel", "Go to Definition of {0}"), Target.DisplayName),
		FText::GetEmpty(), Target.IsAssetTarget() ? GetAssetIcon() : GetSourceIcon(),
		FUIAction(FExecuteAction::CreateLambda([Handle]() { ExecuteNavigation(Handle); })));
}
}

void PopulateRowContextMenu(UToolMenu* InMenu)
{
	if (InMenu == nullptr || !GetDefault<UPTNSettings>()->bShowContextMenu) { return; }
	// A dynamic section is built on its own and cannot see the engine's entries. This delegate type runs later, with the whole menu.
	InMenu->FindOrAddSection("Edit").AddDynamicEntry("JumpToTypeDefinition", FNewToolMenuDelegateLegacy::CreateStatic(&AddNavigationEntry));
}
}
#undef LOCTEXT_NAMESPACE
