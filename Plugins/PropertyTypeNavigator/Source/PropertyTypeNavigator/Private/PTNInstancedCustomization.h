// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"

class FPropertyEditorModule;
class IPropertyHandle;

namespace UE::PTN
{
void RegisterInstancedCustomization(FPropertyEditorModule& PropertyEditorModule);
void UnregisterInstancedCustomization(FPropertyEditorModule& PropertyEditorModule);
bool HasInlineButtonForRow(const TSharedPtr<IPropertyHandle>& Handle);
}
