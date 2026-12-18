// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"

class FPropertyEditorModule;

namespace UE::PropertyTypeNavigator
{
FText GetRowButtonLabel();
FDelegateHandle RegisterRowExtension(FPropertyEditorModule& PropertyEditorModule);
void UnregisterRowExtension(FPropertyEditorModule& PropertyEditorModule, FDelegateHandle& DelegateHandle);
}
