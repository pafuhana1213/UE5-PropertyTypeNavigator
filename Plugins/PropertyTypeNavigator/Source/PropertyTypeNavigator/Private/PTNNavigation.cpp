// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNNavigation.h"
#include "PTNTargetResolver.h"
#include "ContentBrowserModule.h"
#include "IContentBrowserSingleton.h"
#include "Modules/ModuleManager.h"
#include "SourceCodeNavigation.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "PropertyTypeNavigator"

namespace UE::PropertyTypeNavigator
{
FSlateIcon GetAssetIcon()
{
	return FSlateIcon(FAppStyle::GetAppStyleSetName(), "Icons.BrowseContent");
}

FSlateIcon GetSourceIcon()
{
	return FSlateIcon(FAppStyle::GetAppStyleSetName(), "MainFrame.OpenSourceCodeEditor");
}

FText GetTargetTooltipText(const TSharedPtr<IPropertyHandle>& Handle)
{
	const FPTNTarget Target = ResolveTarget(Handle);
	if (!Target.IsValid())
	{
		return FText::GetEmpty();
	}

	if (Target.IsAssetTarget())
	{
		return FText::Format(
			LOCTEXT("AssetTargetTooltip", "{0}\nSelect the asset in the Content Browser"),
			Target.DisplayName
		);
	}

	return FText::Format(
		LOCTEXT("SourceTargetTooltip", "{0}\nOpen the source in the external editor"),
		Target.DisplayName
	);
}

static void SyncBrowserToTargetAsset(const FPTNTarget& Target)
{
	FContentBrowserModule& ContentBrowserModule = FModuleManager::LoadModuleChecked<FContentBrowserModule>("ContentBrowser");
	if (UObject* Object = Target.Object.Get())
	{
		TArray<UObject*> Assets;
		Assets.Add(Object);
		ContentBrowserModule.Get().SyncBrowserToAssets(Assets);
		return;
	}

	if (Target.AssetData.IsValid())
	{
		TArray<FAssetData> AssetDatas;
		AssetDatas.Add(Target.AssetData);
		ContentBrowserModule.Get().SyncBrowserToAssets(AssetDatas);
	}
}

void ExecuteNavigation(const TSharedPtr<IPropertyHandle>& Handle)
{
	const FPTNTarget Target = ResolveTarget(Handle);
	if (!Target.IsValid())
	{
		return;
	}

	switch (Target.Kind)
	{
	case EPTNTargetKind::BlueprintAsset:
	case EPTNTargetKind::StructAsset:
		SyncBrowserToTargetAsset(Target);
		break;
	case EPTNTargetKind::NativeClass:
		if (const UClass* Class = Cast<UClass>(Target.Object.Get()))
		{
			FSourceCodeNavigation::NavigateToClass(Class);
		}
		break;
	case EPTNTargetKind::NativeStruct:
		if (const UScriptStruct* ScriptStruct = Cast<UScriptStruct>(Target.Object.Get()))
		{
			FSourceCodeNavigation::NavigateToStruct(ScriptStruct);
		}
		break;
	default:
		break;
	}
}
}

#undef LOCTEXT_NAMESPACE
