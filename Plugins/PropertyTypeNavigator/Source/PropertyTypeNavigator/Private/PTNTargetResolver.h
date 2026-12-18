// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "AssetRegistry/AssetData.h"
#include "CoreMinimal.h"
#include "PropertyHandle.h"

namespace UE::PropertyTypeNavigator
{
enum class EPTNTargetKind : uint8
{
	None,
	BlueprintAsset,
	StructAsset,
	NativeClass,
	NativeStruct,
};

struct FPTNTarget
{
	EPTNTargetKind Kind = EPTNTargetKind::None;
	TWeakObjectPtr<UObject> Object;
	FAssetData AssetData;
	FText DisplayName;
	FString ComparisonKey;

	bool IsValid() const;
	bool IsAssetTarget() const;
};

bool IsValidHandle(const TSharedPtr<IPropertyHandle>& Handle);
bool IsInstancedObjectProperty(const FProperty* Property);
bool IsSupportedProperty(const FProperty* Property);
FPTNTarget ResolveTarget(const TSharedPtr<IPropertyHandle>& Handle);
}
