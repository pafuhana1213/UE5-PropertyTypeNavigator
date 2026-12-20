// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNInstancedCustomization.h"
#include "PTNRowExtension.h"
#include "PTNRowMenu.h"
#include "PTNSettings.h"
#include "Editor.h"
#include "Engine/DeveloperSettings.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "TimerManager.h"
#include "ToolMenus.h"
#include "UObject/UObjectBase.h"
#include "UObject/UObjectGlobals.h"

class FPTNModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		UE::PTN::RegisterInstancedCustomization(PropertyEditorModule);
		RowExtensionDelegateHandle = UE::PTN::RegisterRowExtension(PropertyEditorModule);
		UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FPTNModule::RegisterMenus));
		UserSettingsChangedHandle = GetMutableDefault<UPTNSettings>()->OnSettingChanged().AddRaw(this, &FPTNModule::OnSettingsChanged);
		ProjectSettingsChangedHandle = GetMutableDefault<UPTNProjectSettings>()->OnSettingChanged().AddRaw(this, &FPTNModule::OnSettingsChanged);
	}

	virtual void ShutdownModule() override
	{
		if (UObjectInitialized())
		{
			if (UPTNSettings* Settings = GetMutableDefault<UPTNSettings>())
			{
				Settings->OnSettingChanged().Remove(UserSettingsChangedHandle);
			}
			if (UPTNProjectSettings* Settings = GetMutableDefault<UPTNProjectSettings>())
			{
				Settings->OnSettingChanged().Remove(ProjectSettingsChangedHandle);
			}
		}
		UToolMenus::UnRegisterStartupCallback(this);
		UToolMenus::UnregisterOwner(this);
		if (FPropertyEditorModule* PropertyEditorModule = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
		{
			UE::PTN::UnregisterRowExtension(*PropertyEditorModule, RowExtensionDelegateHandle);
			UE::PTN::UnregisterInstancedCustomization(*PropertyEditorModule);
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
		Menu->AddDynamicSection("PropertyTypeNavigator", FNewToolMenuDelegate::CreateStatic(&UE::PTN::PopulateRowContextMenu));
	}

	FDelegateHandle RowExtensionDelegateHandle;
	FDelegateHandle UserSettingsChangedHandle;
	FDelegateHandle ProjectSettingsChangedHandle;
};

IMPLEMENT_MODULE(FPTNModule, PropertyTypeNavigator)
