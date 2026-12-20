// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "StructUtils/InstancedStruct.h"
#include "Templates/SubclassOf.h"
#include "UObject/Object.h"
#include "PTNTestTypes.generated.h"

UCLASS(Transient, HideDropdown, NotBlueprintable, EditInlineNew)
class UPTNTestBase : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category="Base") int32 BaseValue = 1;
	UPROPERTY(EditDefaultsOnly, Category="Base") int32 DefaultsOnly = 2;
	UPROPERTY(EditDefaultsOnly, Category="Hidden") int32 DefaultsOnlyAlone = 3;
};

UCLASS(Transient, HideDropdown, NotBlueprintable, EditInlineNew)
class UPTNTestDerived : public UPTNTestBase
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category="Derived") FString DerivedValue = TEXT("Value");
	UPROPERTY(EditAnywhere, Instanced, Category="Derived") TObjectPtr<UPTNTestBase> Nested;
};

USTRUCT()
struct FPTNTestStruct
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category="Struct") TSubclassOf<UObject> StructClass;
};

UCLASS(Transient, HideDropdown, NotBlueprintable)
class UPTNTestHolder : public UObject
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Instanced, Category="Values") TObjectPtr<UObject> DeclaredAsObject;
	UPROPERTY(EditAnywhere, Instanced, Category="Values") TArray<TObjectPtr<UObject>> DeclaredAsObjectArray;
	UPROPERTY(EditAnywhere, Instanced, Category="Values") TObjectPtr<UPTNTestBase> TypedValue;
	UPROPERTY(EditAnywhere, Category="Classes") TSubclassOf<UObject> ClassValue;
	UPROPERTY(EditAnywhere, Category="Structs") FInstancedStruct StructValue;
};
