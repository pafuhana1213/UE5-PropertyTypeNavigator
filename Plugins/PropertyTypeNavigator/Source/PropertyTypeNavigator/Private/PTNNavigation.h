// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Textures/SlateIcon.h"

class IPropertyHandle;

namespace UE::PropertyTypeNavigator
{
FSlateIcon GetAssetIcon();
FSlateIcon GetSourceIcon();
FText GetTargetTooltipText(const TSharedPtr<IPropertyHandle>& Handle);
void ExecuteNavigation(const TSharedPtr<IPropertyHandle>& Handle);
}
