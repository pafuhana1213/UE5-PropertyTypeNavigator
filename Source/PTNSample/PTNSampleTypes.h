// Copyright 2026 pafuhana1213. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "UObject/SoftObjectPtr.h"
#include "PTNSampleTypes.generated.h"

class USoundBase;

/** A designer-defined action that can be stored inline in a data asset. */
UCLASS(Abstract, Blueprintable, BlueprintType, EditInlineNew)
class PTNSAMPLE_API UPTNSampleAction : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
	FText Label;

	/** Hidden on inline instance rows by the sample's project setting; edit class defaults instead. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Designer Notes")
	FString DesignerNote;
};

/** Plays a sound as a native action example. */
UCLASS(BlueprintType, EditInlineNew)
class PTNSAMPLE_API UPTNSampleAction_PlaySound : public UPTNSampleAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
	TSoftObjectPtr<USoundBase> Sound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
	float VolumeMultiplier = 1.0f;
};

/** Waits before the next action runs. */
UCLASS(BlueprintType, EditInlineNew)
class PTNSAMPLE_API UPTNSampleAction_Wait : public UPTNSampleAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Action")
	float Seconds = 1.0f;
};

/** Holds nested inline actions. */
UCLASS(BlueprintType, EditInlineNew)
class PTNSAMPLE_API UPTNSampleAction_Sequence : public UPTNSampleAction
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Instanced, BlueprintReadWrite, Category="Action")
	TArray<TObjectPtr<UPTNSampleAction>> Steps;
};

/** Demonstrates an inline object stored in a property declared as UObject. */
UCLASS(BlueprintType, EditInlineNew, DefaultToInstanced)
class PTNSAMPLE_API UPTNSampleNote : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Note")
	FString Text;
};

/** Common duration for sample effects. */
USTRUCT(BlueprintType)
struct PTNSAMPLE_API FPTNSampleEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Effect")
	float Duration = 1.0f;
};

/** Deals an amount of damage. */
USTRUCT(BlueprintType)
struct PTNSAMPLE_API FPTNSampleEffect_Damage : public FPTNSampleEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Effect")
	float Amount = 25.0f;
};

/** Restores an amount of health. */
USTRUCT(BlueprintType)
struct PTNSAMPLE_API FPTNSampleEffect_Heal : public FPTNSampleEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Effect")
	float Amount = 10.0f;
};
