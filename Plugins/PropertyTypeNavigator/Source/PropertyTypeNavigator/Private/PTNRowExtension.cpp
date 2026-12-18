// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNRowExtension.h"
#include "PTNInstancedCustomization.h"
#include "PTNNavigation.h"
#include "PTNTargetResolver.h"
#include "PropertyTypeNavigatorSettings.h"
#include "Editor.h"
#include "IDetailTreeNode.h"
#include "IDetailsView.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "PropertyTypeNavigator"
namespace UE::PropertyTypeNavigator
{
namespace
{
TArray<TWeakPtr<IDetailsView>> WidenedViews;

// The default right column only has room for Reset to Default, so widen it once per view when a button becomes visible.
// This runs inside Slate's layout pass: only record the view here and change the width on the next tick.
void ReserveWidening(const TWeakPtr<IDetailTreeNode>& WeakOwnerTreeNode)
{
	if (GEditor == nullptr) { return; }
	TSharedPtr<IDetailTreeNode> OwnerTreeNode = WeakOwnerTreeNode.Pin();
	TSharedPtr<IDetailsView> View = OwnerTreeNode.IsValid() ? OwnerTreeNode->GetNodeDetailsViewSharedPtr() : nullptr;
	if (!View.IsValid()) { return; }
	if (WidenedViews.ContainsByPredicate([&View](const TWeakPtr<IDetailsView>& Candidate) { return Candidate.HasSameObject(View.Get()); })) { return; }
	WidenedViews.RemoveAll([](const TWeakPtr<IDetailsView>& Candidate) { return !Candidate.IsValid(); });
	WidenedViews.Add(View);
	TWeakPtr<IDetailsView> WeakView = View;
	GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateLambda([WeakView]()
	{
		if (TSharedPtr<IDetailsView> CurrentView = WeakView.Pin())
		{
			CurrentView->SetRightColumnMinWidth(CurrentView->GetRightColumnMinWidth() + 22.f);
			CurrentView->ForceRefresh();
		}
	}));
}

void HandleGlobalRowExtension(const FOnGenerateGlobalRowExtensionArgs& Args, TArray<FPropertyRowExtensionButton>& OutButtons)
{
	TSharedPtr<IPropertyHandle> Handle = Args.PropertyHandle;
	if (!GetDefault<UPropertyTypeNavigatorSettings>()->bShowRowButton || !IsValidHandle(Handle)
		|| !IsSupportedProperty(Handle->GetProperty()) || HasInlineButtonForRow(Handle)) { return; }
	FPropertyRowExtensionButton& Button = OutButtons.AddDefaulted_GetRef();
	Button.Icon = TAttribute<FSlateIcon>::CreateLambda([Handle]() { return ResolveTarget(Handle).IsAssetTarget() ? GetAssetIcon() : GetSourceIcon(); });
	Button.Label = GetRowButtonLabel();
	Button.ToolTip = TAttribute<FText>::CreateLambda([Handle]() { return GetTargetTooltipText(Handle); });
	Button.UIAction = FUIAction(
		FExecuteAction::CreateLambda([Handle]() { ExecuteNavigation(Handle); }),
		FCanExecuteAction::CreateLambda([Handle]() { return ResolveTarget(Handle).IsValid(); }),
		FIsActionChecked(),
		FIsActionButtonVisible::CreateLambda([Handle, WeakOwnerTreeNode = Args.OwnerTreeNode]()
		{
			const bool bVisible = ResolveTarget(Handle).IsValid();
			if (bVisible && GetDefault<UPropertyTypeNavigatorSettings>()->bAutoWidenRightColumn) { ReserveWidening(WeakOwnerTreeNode); }
			return bVisible;
		}));
}
}

FText GetRowButtonLabel()
{
	return LOCTEXT("ButtonLabel", "Go to Type Definition");
}

FDelegateHandle RegisterRowExtension(FPropertyEditorModule& PropertyEditorModule)
{
	return PropertyEditorModule.GetGlobalRowExtensionDelegate().AddStatic(&HandleGlobalRowExtension);
}

void UnregisterRowExtension(FPropertyEditorModule& PropertyEditorModule, FDelegateHandle& DelegateHandle)
{
	if (DelegateHandle.IsValid())
	{
		PropertyEditorModule.GetGlobalRowExtensionDelegate().Remove(DelegateHandle);
		DelegateHandle.Reset();
	}

	WidenedViews.Reset();
}
}
#undef LOCTEXT_NAMESPACE
