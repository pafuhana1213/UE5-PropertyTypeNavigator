// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNSampleDataAsset.h"
#include "GameFramework/Actor.h"

void UPTNSampleDataAsset::FillWithSampleValues(TSubclassOf<UPTNSampleAction> BlueprintActionClass, TSubclassOf<AActor> BlueprintActorClass, UScriptStruct* UserDefinedStruct)
{
	UClass* SelectedActionClass = BlueprintActionClass ? BlueprintActionClass.Get() : UPTNSampleAction_PlaySound::StaticClass();
	MainAction = NewObject<UPTNSampleAction>(this, SelectedActionClass, NAME_None, RF_Transactional);
	MainAction->Label = FText::FromString(BlueprintActionClass ? TEXT("Main: custom Blueprint action") : TEXT("Main: play sound (native)"));

	Actions.Reset();
	UPTNSampleAction_PlaySound* PlaySound = NewObject<UPTNSampleAction_PlaySound>(this, UPTNSampleAction_PlaySound::StaticClass(), NAME_None, RF_Transactional);
	PlaySound->Label = FText::FromString(TEXT("Play sound (native)"));
	Actions.Add(PlaySound);

	UPTNSampleAction_Wait* Wait = NewObject<UPTNSampleAction_Wait>(this, UPTNSampleAction_Wait::StaticClass(), NAME_None, RF_Transactional);
	Wait->Label = FText::FromString(TEXT("Wait (native)"));
	Actions.Add(Wait);

	UPTNSampleAction_Sequence* Sequence = NewObject<UPTNSampleAction_Sequence>(this, UPTNSampleAction_Sequence::StaticClass(), NAME_None, RF_Transactional);
	Sequence->Label = FText::FromString(TEXT("Sequence (nested actions)"));
	UPTNSampleAction_Wait* NestedWait = NewObject<UPTNSampleAction_Wait>(this, UPTNSampleAction_Wait::StaticClass(), NAME_None, RF_Transactional);
	NestedWait->Label = FText::FromString(TEXT("Nested wait (native)"));
	Sequence->Steps.Add(NestedWait);
	UPTNSampleAction* NestedCustom = NewObject<UPTNSampleAction>(this, BlueprintActionClass ? BlueprintActionClass.Get() : UPTNSampleAction_PlaySound::StaticClass(), NAME_None, RF_Transactional);
	NestedCustom->Label = FText::FromString(BlueprintActionClass ? TEXT("Nested custom Blueprint action") : TEXT("Nested play sound (native)"));
	Sequence->Steps.Add(NestedCustom);
	Actions.Add(Sequence);

	UPTNSampleNote* Note = NewObject<UPTNSampleNote>(this, UPTNSampleNote::StaticClass(), NAME_None, RF_Transactional);
	Note->Text = TEXT("Declared as UObject; the button opens the native note class.");
	DeclaredAsObject = Note;

	AnyStruct.InitializeAs(UserDefinedStruct ? UserDefinedStruct : FPTNSampleEffect_Heal::StaticStruct());
	FPTNSampleEffect_Damage& Damage = Effect.InitializeAs<FPTNSampleEffect_Damage>();
	Damage.Duration = 2.0f;
	Damage.Amount = 25.0f;

	Effects.Reset();
	FPTNSampleEffect_Damage& ArrayDamage = Effects.AddDefaulted_GetRef().InitializeAs<FPTNSampleEffect_Damage>();
	ArrayDamage.Duration = 1.5f;
	ArrayDamage.Amount = 40.0f;
	FPTNSampleEffect_Heal& ArrayHeal = Effects.AddDefaulted_GetRef().InitializeAs<FPTNSampleEffect_Heal>();
	ArrayHeal.Duration = 3.0f;
	ArrayHeal.Amount = 15.0f;

	ActionClass = BlueprintActionClass;
	ActorClass = BlueprintActorClass.Get();
	MarkPackageDirty();
}
