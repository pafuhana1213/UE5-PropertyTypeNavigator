// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNInstancedCustomization.h"
#include "PTNRowExtension.h"
#include "PTNRowMenu.h"
#include "PropertyTypeNavigatorSettings.h"
#include "Editor.h"
#include "Engine/DeveloperSettings.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "TimerManager.h"
#include "ToolMenus.h"
#include "UObject/UObjectBase.h"
#include "UObject/UObjectGlobals.h"

class FPropertyTypeNavigatorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		UE::PropertyTypeNavigator::RegisterInstancedCustomization(PropertyEditorModule);
		RowExtensionDelegateHandle = UE::PropertyTypeNavigator::RegisterRowExtension(PropertyEditorModule);
		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPropertyTypeNavigatorModule::RegisterMenus));
		UserSettingsChangedHandle = GetMutableDefault<UPropertyTypeNavigatorSettings>()->OnSettingChanged().AddRaw(this, &FPropertyTypeNavigatorModule::OnSettingsChanged);
		ProjectSettingsChangedHandle = GetMutableDefault<UPropertyTypeNavigatorProjectSettings>()->OnSettingChanged().AddRaw(this, &FPropertyTypeNavigatorModule::OnSettingsChanged);
	}

	virtual void ShutdownModule() override
	{
		if (UObjectInitialized())
		{
			if (UPropertyTypeNavigatorSettings* Settings = GetMutableDefault<UPropertyTypeNavigatorSettings>())
			{
				Settings->OnSettingChanged().Remove(UserSettingsChangedHandle);
			}
			if (UPropertyTypeNavigatorProjectSettings* Settings = GetMutableDefault<UPropertyTypeNavigatorProjectSettings>())
			{
				Settings->OnSettingChanged().Remove(ProjectSettingsChangedHandle);
			}
		}
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
		if (FPropertyEditorModule* PropertyEditorModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
		{
			UE::PropertyTypeNavigator::UnregisterRowExtension(*PropertyEditorModule, RowExtensionDelegateHandle);
			UE::PropertyTypeNavigator::UnregisterInstancedCustomization(*PropertyEditorModule);
		}
	}

private:
	void OnSettingsChanged(UObject*, FPropertyChangedEvent&)
	{
		if (GEditor == nullptr) { return; }
		// Deferred to the next tick because the settings panel that sent this notification is itself a Details panel.
		GEditor->GetTimerManager()->SetTimerForNextTick(FTimerDelegate::CreateLambda([]()
		{
			if (FPropertyEditorModule* PropertyEditorModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
			{
				PropertyEditorModule->NotifyCustomizationModuleChanged();
			}
		}));
	}

	void RegisterMenus()
	{
		FToolMenuOwnerScoped OwnerScoped(this);
		UToolMenu* Menu = UToolMenus::Get()->ExtendMenu(UE::PropertyEditor::RowContextMenuName);
		Menu->AddDynamicSection("PropertyTypeNavigator", FNewToolMenuDelegate::CreateStatic(&UE::PropertyTypeNavigator::PopulateRowContextMenu));
	}

	FDelegateHandle RowExtensionDelegateHandle;
	FDelegateHandle UserSettingsChangedHandle;
	FDelegateHandle ProjectSettingsChangedHandle;
};

IMPLEMENT_MODULE(FPropertyTypeNavigatorModule, PropertyTypeNavigator)
