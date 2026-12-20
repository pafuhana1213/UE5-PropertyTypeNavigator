// Copyright 2026 pafuhana1213. All Rights Reserved.

#include "PTNInstancedCustomization.h"
#include "PTNNavigation.h"
#include "PTNSettings.h"
#include "PTNTargetResolver.h"

#include "DetailWidgetRow.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyTypeCustomization.h"
#include "PropertyEditorModule.h"
#include "PropertyHandle.h"
#include "Styling/AppStyle.h"
#include "Types/ISlateMetaData.h"
#include "UObject/UnrealType.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "PropertyTypeNavigator"
namespace UE::PTN
{
namespace
{
// Property type customizations are looked up from the value's class up to UObject, so a single registration at the root
// covers every class. A customization registered for a class in between wins over this one.
const FName ObjectTypeName(TEXT("Object"));
TSharedPtr<IPropertyTypeIdentifier> ObjectIdentifier;

// Rows that currently have the inline button, used to avoid showing the row button as well.
// The customization is chosen by the value's class, so this cannot be decided from the declared type.
// The property and first raw value narrow the lookup; the property node distinguishes views.
struct FPTNRowKey
{
	const FProperty* Property = nullptr;
	const void* RawData = nullptr;
	bool operator==(const FPTNRowKey& Other) const { return Property == Other.Property && RawData == Other.RawData; }
	friend uint32 GetTypeHash(const FPTNRowKey& Key) { return HashCombine(::GetTypeHash(Key.Property), ::GetTypeHash(Key.RawData)); }
};

struct FPTNRowState
{
	TMap<FPTNRowKey, TArray<TWeakPtr<IPropertyHandle>>> Rows;
};
TSharedPtr<FPTNRowState> LiveRows;

FPTNRowKey MakeRowKey(const TSharedPtr<IPropertyHandle>& Handle)
{
	FPTNRowKey Key;
	if (IsValidHandle(Handle))
	{
		Key.Property = Handle->GetProperty();
		Handle->EnumerateConstRawData([&Key](const void* RawData, int32, int32)
		{
			Key.RawData = RawData;
			return false;
		});
	}
	return Key;
}

bool IsDefaultsOnlyPropertyInPackages(const FProperty* Property, const TArray<FName>& Packages)
{
	if (Property == nullptr || !Property->HasAnyPropertyFlags(CPF_DisableEditOnInstance)) { return false; }
	// For properties added in a Blueprint, use the closest native parent.
	const UClass* OwnerClass = Property->GetOwnerClass();
	while (OwnerClass != nullptr && !OwnerClass->HasAnyClassFlags(CLASS_Native))
	{
		OwnerClass = OwnerClass->GetSuperClass();
	}
	return OwnerClass != nullptr && Packages.Contains(OwnerClass->GetPackage()->GetFName());
}

// Returns true when the whole handle is hidden. A category is hidden only when everything inside it is.
bool HideDefaultsOnlyChildren(const TSharedPtr<IPropertyHandle>& Handle, const TArray<FName>& Packages)
{
	if (!Handle.IsValid() || !Handle->IsValidHandle()) { return false; }
	if (!Handle->IsCategoryHandle())
	{
		if (!IsDefaultsOnlyPropertyInPackages(Handle->GetProperty(), Packages)) { return false; }
		Handle->MarkHiddenByCustomization();
		return true;
	}

	uint32 NumChildren = 0;
	Handle->GetNumChildren(NumChildren);
	bool bAllHidden = NumChildren > 0;
	for (uint32 Index = 0; Index < NumChildren; ++Index)
	{
		bAllHidden &= HideDefaultsOnlyChildren(Handle->GetChildHandle(Index), Packages);
	}
	return bAllHidden;
}

class FPTNObjectIdentifier final : public IPropertyTypeIdentifier
{
public:
	virtual bool IsPropertyTypeCustomized(const IPropertyHandle& Handle) const override
	{
		// Leave the standard row alone unless there is something to add or to hide.
		return (GetDefault<UPTNSettings>()->bShowInlineButton || !GetDefault<UPTNProjectSettings>()->HideDefaultsOnlyChildrenPackages.IsEmpty())
			&& IsInstancedObjectProperty(Handle.GetProperty());
	}
};

class FPTNInstancedObjectCustomization final : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance() { return MakeShareable(new FPTNInstancedObjectCustomization); }
	virtual ~FPTNInstancedObjectCustomization() override { UnregisterRow(); }

	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> PropertyHandle, FDetailWidgetRow& HeaderRow, IPropertyTypeCustomizationUtils&) override
	{
		HeaderRow.NameContent()[PropertyHandle->CreatePropertyNameWidget()];
		if (!GetDefault<UPTNSettings>()->bShowInlineButton)
		{
			HeaderRow.ValueContent().MinDesiredWidth(250.f)[PropertyHandle->CreatePropertyValueWidget(false)];
			return;
		}

		TSharedPtr<IPropertyHandle> Handle = PropertyHandle;
		RegisterRow(Handle);
		HeaderRow.ValueContent().MinDesiredWidth(250.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f)[PropertyHandle->CreatePropertyValueWidget(false)]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(4.f, 0.f, 0.f, 0.f)
				[
					SNew(SButton)
					.AddMetaData<FTagMetaData>(TEXT("PropertyTypeNavigator.InlineButton"))
					.ButtonStyle(FAppStyle::Get(), "SimpleButton")
					.ToolTipText(TAttribute<FText>::CreateLambda([Handle]() { return GetTargetTooltipText(Handle); }))
					.Visibility(TAttribute<EVisibility>::CreateLambda([Handle]() { return ResolveTarget(Handle).IsValid() ? EVisibility::Visible : EVisibility::Collapsed; }))
					.OnClicked(FOnClicked::CreateLambda([Handle]() { ExecuteNavigation(Handle); return FReply::Handled(); }))
					[
						SNew(SImage).Image(TAttribute<const FSlateBrush*>::CreateLambda([Handle]()
						{
							return ResolveTarget(Handle).IsAssetTarget() ? GetAssetIcon().GetIcon() : GetSourceIcon().GetIcon();
						}))
					]
				]
			];
	}

	virtual void CustomizeChildren(TSharedRef<IPropertyHandle> PropertyHandle, IDetailChildrenBuilder& ChildBuilder, IPropertyTypeCustomizationUtils&) override
	{
		if (TSharedPtr<IPropertyHandle> ObjectHandle = PropertyHandle->GetChildHandle(0))
		{
			uint32 NumChildren = 0;
			ObjectHandle->GetNumChildren(NumChildren);
			const TArray<FName>& Packages = GetDefault<UPTNProjectSettings>()->HideDefaultsOnlyChildrenPackages;
			for (uint32 Index = 0; Index < NumChildren; ++Index)
			{
				TSharedPtr<IPropertyHandle> Child = ObjectHandle->GetChildHandle(Index);
				// Category handles have no property. They must be passed on as well, or everything inside them disappears.
				if (!Child.IsValid() || !Child->IsValidHandle()) { continue; }
				if (!Packages.IsEmpty() && HideDefaultsOnlyChildren(Child, Packages)) { continue; }
				ChildBuilder.AddProperty(Child.ToSharedRef());
			}
		}
	}

private:
	void RegisterRow(const TSharedPtr<IPropertyHandle>& Handle)
	{
		UnregisterRow();
		const FPTNRowKey Key = MakeRowKey(Handle);
		if (Key.Property != nullptr && Key.RawData != nullptr && LiveRows.IsValid())
		{
			RowKey = Key;
			RowHandle = Handle;
			RowState = LiveRows;
			RowState->Rows.FindOrAdd(Key).Add(Handle);
		}
	}

	void UnregisterRow()
	{
		if (!RowState.IsValid()) { return; }
		if (TArray<TWeakPtr<IPropertyHandle>>* Handles = RowState->Rows.Find(RowKey))
		{
			Handles->RemoveAll([this](const TWeakPtr<IPropertyHandle>& Candidate)
			{
				return !Candidate.IsValid() || Candidate.HasSameObject(RowHandle.Pin().Get());
			});
			if (Handles->IsEmpty()) { RowState->Rows.Remove(RowKey); }
		}
		RowState.Reset();
		RowHandle.Reset();
	}

	// State remains alive when customization destruction follows module shutdown.
	TSharedPtr<FPTNRowState> RowState;
	FPTNRowKey RowKey;
	TWeakPtr<IPropertyHandle> RowHandle;
};
}

bool HasInlineButtonForRow(const TSharedPtr<IPropertyHandle>& Handle)
{
	if (!LiveRows.IsValid()) { return false; }
	const TArray<TWeakPtr<IPropertyHandle>>* Candidates = LiveRows->Rows.Find(MakeRowKey(Handle));
	if (Candidates == nullptr) { return false; }
	for (const TWeakPtr<IPropertyHandle>& Candidate : *Candidates)
	{
		if (TSharedPtr<IPropertyHandle> Existing = Candidate.Pin())
		{
			if (Existing->IsSamePropertyNode(Handle)) { return true; }
		}
	}
	return false;
}

void RegisterInstancedCustomization(FPropertyEditorModule& PropertyEditorModule)
{
	LiveRows = MakeShared<FPTNRowState>();
	ObjectIdentifier = MakeShared<FPTNObjectIdentifier>();
	PropertyEditorModule.RegisterCustomPropertyTypeLayout(ObjectTypeName,
		FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FPTNInstancedObjectCustomization::MakeInstance), ObjectIdentifier);
}

void UnregisterInstancedCustomization(FPropertyEditorModule& PropertyEditorModule)
{
	PropertyEditorModule.UnregisterCustomPropertyTypeLayout(ObjectTypeName, ObjectIdentifier);
	PropertyEditorModule.NotifyCustomizationModuleChanged();
	ObjectIdentifier.Reset();
	LiveRows.Reset();
}
}
#undef LOCTEXT_NAMESPACE
