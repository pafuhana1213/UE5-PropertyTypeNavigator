// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "PTNSampleTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "Templates/SubclassOf.h"
#include "UObject/SoftObjectPtr.h"
#include "PTNSampleDataAsset.generated.h"

class AActor;

/** Values covering every property type supported by Property Type Navigator. */
UCLASS(BlueprintType)
class PTNSAMPLE_API UPTNSampleDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** Jump to the native or Blueprint class of one inline action. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="1 Instanced Objects")
	TObjectPtr<UPTNSampleAction> MainAction;

	/** Jump from each array element to its action class. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="1 Instanced Objects")
	TArray<TObjectPtr<UPTNSampleAction>> Actions;

	/** Jump to the concrete class even though this property is declared as UObject. */
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="1 Instanced Objects")
	TObjectPtr<UObject> DeclaredAsObject;

	/** Jump to a native effect struct or a user-defined struct asset. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="2 Instanced Structs")
	FInstancedStruct AnyStruct;

	/** Jump to the native damage effect struct. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="2 Instanced Structs")
	TInstancedStruct<FPTNSampleEffect> Effect;

	/** Jump from each array element to a native effect struct. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="2 Instanced Structs")
	TArray<TInstancedStruct<FPTNSampleEffect>> Effects;

	/** Jump to the Blueprint action class. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="3 Class References")
	TSubclassOf<UPTNSampleAction> ActionClass;

	/** Jump to the actor Blueprint through a soft class reference. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="3 Class References")
	TSoftClassPtr<AActor> ActorClass;

	/** Populate this asset with reproducible examples from editor Python. */
	UFUNCTION(BlueprintCallable, Category="Property Type Navigator Sample")
	void FillWithSampleValues(TSubclassOf<UPTNSampleAction> BlueprintActionClass, TSubclassOf<AActor> BlueprintActorClass, UScriptStruct* UserDefinedStruct);
};
