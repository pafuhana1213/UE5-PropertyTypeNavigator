// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNTargetResolver.h"
#include "PropertyTypeNavigatorSettings.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "Modules/ModuleManager.h"
#include "SourceCodeNavigation.h"
#include "StructUtils/InstancedStruct.h"
#include "StructUtils/UserDefinedStruct.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/UnrealType.h"

namespace UE::PropertyTypeNavigator
{
bool FPTNTarget::IsValid() const
{
	switch (Kind)
	{
	case EPTNTargetKind::BlueprintAsset:
	case EPTNTargetKind::StructAsset: return Object.IsValid() || AssetData.IsValid();
	case EPTNTargetKind::NativeClass:
	case EPTNTargetKind::NativeStruct: return Object.IsValid();
	default: return false;
	}
}
bool FPTNTarget::IsAssetTarget() const
{
	return Kind == EPTNTargetKind::BlueprintAsset || Kind == EPTNTargetKind::StructAsset;
}
bool IsInstancedObjectProperty(const FProperty* Property)
{
	if (Property == nullptr || CastField<FClassProperty>(Property) != nullptr
		|| CastField<FSoftClassProperty>(Property) != nullptr || CastField<FSoftObjectProperty>(Property) != nullptr)
	{
		return false;
	}
	// Only UPROPERTY(Instanced). Checking CLASS_EditInlineNew as well would also match plain asset references
	// such as UMediaSource.
	const FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property);
	return ObjectProperty != nullptr && ObjectProperty->HasAnyPropertyFlags(CPF_PersistentInstance);
}

bool IsValidHandle(const TSharedPtr<IPropertyHandle>& Handle)
{
	return Handle.IsValid() && Handle->IsValidHandle() && Handle->GetProperty() != nullptr;
}

bool IsSupportedProperty(const FProperty* Property)
{
	if (Property == nullptr)
	{
		return false;
	}

	if (CastField<FClassProperty>(Property) != nullptr || CastField<FSoftClassProperty>(Property) != nullptr)
	{
		return GetDefault<UPropertyTypeNavigatorSettings>()->bIncludeClassReferences;
	}

	if (CastField<FSoftObjectProperty>(Property) != nullptr)
	{
		return false;
	}

	if (const FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
	{
		return IsInstancedObjectProperty(ObjectProperty);
	}

	if (const FStructProperty* StructProperty = CastField<FStructProperty>(Property))
	{
		return StructProperty->Struct == FInstancedStruct::StaticStruct();
	}

	return false;
}

static FPTNTarget ResolveClassTarget(UClass* Class)
{
	if (Class == nullptr)
	{
		return {};
	}

	if (UBlueprint* Blueprint = Cast<UBlueprint>(Class->ClassGeneratedBy))
	{
		return {
			EPTNTargetKind::BlueprintAsset,
			Blueprint,
			FAssetData(),
			Class->GetDisplayNameText(),
			Blueprint->GetPathName(),
		};
	}

	if (FSourceCodeNavigation::CanNavigateToClass(Class))
	{
		return {
			EPTNTargetKind::NativeClass,
			Class,
			FAssetData(),
			Class->GetDisplayNameText(),
			Class->GetPathName(),
		};
	}

	return {};
}

static FPTNTarget ResolveStructTarget(const UScriptStruct* ScriptStruct)
{
	if (ScriptStruct == nullptr)
	{
		return {};
	}

	if (const UUserDefinedStruct* UserDefinedStruct = Cast<UUserDefinedStruct>(ScriptStruct))
	{
		UUserDefinedStruct* MutableUserDefinedStruct = const_cast<UUserDefinedStruct*>(UserDefinedStruct);
		return {
			EPTNTargetKind::StructAsset,
			MutableUserDefinedStruct,
			FAssetData(),
			ScriptStruct->GetDisplayNameText(),
			MutableUserDefinedStruct->GetPathName(),
		};
	}

	if (FSourceCodeNavigation::CanNavigateToStruct(ScriptStruct))
	{
		UScriptStruct* MutableScriptStruct = const_cast<UScriptStruct*>(ScriptStruct);
		return {
			EPTNTargetKind::NativeStruct,
			MutableScriptStruct,
			FAssetData(),
			ScriptStruct->GetDisplayNameText(),
			MutableScriptStruct->GetPathName(),
		};
	}

	return {};
}

static FString GetBlueprintAssetObjectPathFromClassPath(const FSoftObjectPath& ClassPath)
{
	FString AssetObjectPath = ClassPath.GetAssetPathString();
	if (AssetObjectPath.IsEmpty() || AssetObjectPath.StartsWith(TEXT("/Script/")))
	{
		return {};
	}

	if (AssetObjectPath.EndsWith(TEXT("_C")))
	{
		AssetObjectPath.LeftChopInline(2);
	}

	return AssetObjectPath;
}

// Called from widget attributes every frame, so this must never load the class.
static FPTNTarget ResolveUnloadedSoftClassTarget(const FSoftObjectPath& ClassPath)
{
	if (ClassPath.IsNull())
	{
		return {};
	}

	const FString ClassObjectPath = ClassPath.GetAssetPathString();
	if (ClassObjectPath.StartsWith(TEXT("/Script/")))
	{
		if (UClass* NativeClass = FindObject<UClass>(nullptr, *ClassObjectPath))
		{
			return ResolveClassTarget(NativeClass);
		}

		if (UClass* ResolvedClass = Cast<UClass>(ClassPath.ResolveObject()))
		{
			return ResolveClassTarget(ResolvedClass);
		}

		return {};
	}

	const FString AssetObjectPath = GetBlueprintAssetObjectPathFromClassPath(ClassPath);
	if (AssetObjectPath.IsEmpty())
	{
		return {};
	}

	FAssetRegistryModule& AssetRegistryModule = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry");
	const FAssetData AssetData = AssetRegistryModule.Get().GetAssetByObjectPath(FSoftObjectPath(AssetObjectPath));
	if (!AssetData.IsValid())
	{
		return {};
	}

	return {
		EPTNTargetKind::BlueprintAsset,
		nullptr,
		AssetData,
		FText::FromName(AssetData.AssetName),
		AssetData.GetSoftObjectPath().ToString(),
	};
}

static FPTNTarget ResolveSoftClassTarget(const FSoftObjectPtr& SoftObjectPtr)
{
	if (UClass* LoadedClass = Cast<UClass>(SoftObjectPtr.Get()))
	{
		return ResolveClassTarget(LoadedClass);
	}

	return ResolveUnloadedSoftClassTarget(SoftObjectPtr.ToSoftObjectPath());
}

template <typename ResolveValueFuncType>
static FPTNTarget ResolveUniformTarget(const TSharedPtr<IPropertyHandle>& Handle, ResolveValueFuncType ResolveValueFunc)
{
	FPTNTarget UniformTarget;
	bool bHasValue = false;
	bool bIsMismatch = false;

	Handle->EnumerateConstRawData(
		[&UniformTarget, &bHasValue, &bIsMismatch, &ResolveValueFunc](const void* RawData, const int32, const int32)
		{
			const FPTNTarget CurrentTarget = RawData != nullptr ? ResolveValueFunc(RawData) : FPTNTarget();
			if (!CurrentTarget.IsValid())
			{
				bIsMismatch = true;
				return false;
			}

			if (!bHasValue)
			{
				UniformTarget = CurrentTarget;
				bHasValue = true;
				return true;
			}

			if (UniformTarget.Kind != CurrentTarget.Kind || UniformTarget.ComparisonKey != CurrentTarget.ComparisonKey)
			{
				bIsMismatch = true;
				return false;
			}

			return true;
		}
	);

	return bHasValue && !bIsMismatch ? UniformTarget : FPTNTarget();
}

static FPTNTarget ResolveObjectPropertyTarget(const TSharedPtr<IPropertyHandle>& Handle, const FObjectPropertyBase* ObjectProperty)
{
	return ResolveUniformTarget(
		Handle,
		[ObjectProperty](const void* RawData)
		{
			const UObject* Object = ObjectProperty->GetObjectPropertyValue(RawData);
			return ResolveClassTarget(Object != nullptr ? Object->GetClass() : nullptr);
		}
	);
}

static FPTNTarget ResolveClassPropertyTarget(const TSharedPtr<IPropertyHandle>& Handle, const FClassProperty* ClassProperty)
{
	return ResolveUniformTarget(
		Handle,
		[ClassProperty](const void* RawData)
		{
			return ResolveClassTarget(Cast<UClass>(ClassProperty->GetObjectPropertyValue(RawData)));
		}
	);
}

static FPTNTarget ResolveSoftClassPropertyTarget(const TSharedPtr<IPropertyHandle>& Handle, const FSoftClassProperty* SoftClassProperty)
{
	return ResolveUniformTarget(
		Handle,
		[SoftClassProperty](const void* RawData)
		{
			return ResolveSoftClassTarget(SoftClassProperty->GetPropertyValue(RawData));
		}
	);
}

static FPTNTarget ResolveInstancedStructTarget(const TSharedPtr<IPropertyHandle>& Handle)
{
	return ResolveUniformTarget(
		Handle,
		[](const void* RawData)
		{
			const FInstancedStruct* InstancedStruct = static_cast<const FInstancedStruct*>(RawData);
			return ResolveStructTarget(InstancedStruct != nullptr ? InstancedStruct->GetScriptStruct() : nullptr);
		}
	);
}

FPTNTarget ResolveTarget(const TSharedPtr<IPropertyHandle>& Handle)
{
	if (!IsValidHandle(Handle))
	{
		return {};
	}

	const FProperty* Property = Handle->GetProperty();
	if (!IsSupportedProperty(Property))
	{
		return {};
	}

	if (const FClassProperty* ClassProperty = CastField<FClassProperty>(Property))
	{
		return ResolveClassPropertyTarget(Handle, ClassProperty);
	}

	if (const FSoftClassProperty* SoftClassProperty = CastField<FSoftClassProperty>(Property))
	{
		return ResolveSoftClassPropertyTarget(Handle, SoftClassProperty);
	}

	if (const FObjectPropertyBase* ObjectProperty = CastField<FObjectPropertyBase>(Property))
	{
		return ResolveObjectPropertyTarget(Handle, ObjectProperty);
	}

	if (CastField<FStructProperty>(Property) != nullptr)
	{
		return ResolveInstancedStructTarget(Handle);
	}

	return {};
}
}
