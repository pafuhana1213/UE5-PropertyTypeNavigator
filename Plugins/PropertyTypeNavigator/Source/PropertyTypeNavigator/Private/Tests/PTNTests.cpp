// Copyright 2026 pafuhana1213. All Rights Reserved.
#include "PTNTestTypes.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "DetailsViewArgs.h"
#include "DetailWidgetRow.h"
#include "Framework/Application/SlateApplication.h"
#include "IDetailTreeNode.h"
#include "IDetailsView.h"
#include "IDetailChildrenBuilder.h"
#include "IPropertyRowGenerator.h"
#include "IPropertyTypeCustomization.h"
#include "Misc/AutomationTest.h"
#include "Layout/Children.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "PropertyEditorDelegates.h"
#include "PropertyHandle.h"
#include "PTNSettings.h"
#include "../PTNRowExtension.h"
#include "Types/ISlateMetaData.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

namespace UE::PTN::Tests
{
constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter;
// Rows are only built when a window is really drawn, so these tests are skipped with -NullRHI.
constexpr EAutomationTestFlags WindowFlags = Flags | EAutomationTestFlags::NonNullRHI;

struct FSettingsRestore
{
	UPTNSettings* User = GetMutableDefault<UPTNSettings>();
	UPTNProjectSettings* Project = GetMutableDefault<UPTNProjectSettings>();
	bool bInline = User->bShowInlineButton;
	bool bRow = User->bShowRowButton;
	bool bMenu = User->bShowContextMenu;
	bool bClasses = User->bIncludeClassReferences;
	bool bWiden = User->bAutoWidenRightColumn;
	TArray<FName> Packages = Project->HideDefaultsOnlyChildrenPackages;
	~FSettingsRestore()
	{
		User->bShowInlineButton = bInline;
		User->bShowRowButton = bRow;
		User->bShowContextMenu = bMenu;
		User->bIncludeClassReferences = bClasses;
		User->bAutoWidenRightColumn = bWiden;
		Project->HideDefaultsOnlyChildrenPackages = Packages;
	}
};

TStrongObjectPtr<UPTNTestHolder> MakeHolder()
{
	TStrongObjectPtr<UPTNTestHolder> Holder(NewObject<UPTNTestHolder>(GetTransientPackage()));
	UPTNTestDerived* Value = NewObject<UPTNTestDerived>(Holder.Get());
	Value->Nested = NewObject<UPTNTestBase>(Value);
	Holder->DeclaredAsObject = Value;
	Holder->DeclaredAsObjectArray.Add(NewObject<UPTNTestBase>(Holder.Get()));
	Holder->TypedValue = NewObject<UPTNTestBase>(Holder.Get());
	return Holder;
}

void DumpTree(const TSharedRef<IDetailTreeNode>& Node, FString& Output, TSet<FString>* Paths = nullptr)
{
	TSharedPtr<IPropertyHandle> Handle = Node->CreatePropertyHandle();
	const FString Path = Handle.IsValid() && Handle->IsValidHandle() ? Handle->GeneratePathToProperty() : TEXT("");
	const FString Display = Handle.IsValid() && Handle->IsValidHandle() ? Handle->GetPropertyDisplayName().ToString() : TEXT("");
	Output += FString::Printf(TEXT("%d|%s|%s|%s\n"), static_cast<int32>(Node->GetNodeType()), *Node->GetNodeName().ToString(), *Display, *Path);
	if (Paths && !Path.IsEmpty()) { Paths->Add(Path); }
	TArray<TSharedRef<IDetailTreeNode>> Children;
	Node->GetChildren(Children, true);
	for (const TSharedRef<IDetailTreeNode>& Child : Children) { DumpTree(Child, Output, Paths); }
}

FString GenerateTree(UObject* Object, TSet<FString>* Paths = nullptr)
{
	FPropertyEditorModule& Editor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
	TSharedRef<IPropertyRowGenerator> Generator = Editor.CreatePropertyRowGenerator(FPropertyRowGeneratorArgs());
	Generator->SetObjects({Object});
	FString Output;
	for (const TSharedRef<IDetailTreeNode>& Root : Generator->GetRootTreeNodes()) { DumpTree(Root, Output, Paths); }
	return Output;
}

TSharedRef<IDetailsView> MakeView(UObject* Object)
{
	FDetailsViewArgs Args;
	Args.bUpdatesFromSelection = false;
	TSharedRef<IDetailsView> View = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);
	View->SetObject(Object, true);
	View->SetRootExpansionStates(true, true);
	return View;
}

TSharedRef<SWindow> Show(const TSharedRef<IDetailsView>& View)
{
	TSharedRef<SWindow> Window = SNew(SWindow).Title(FText::FromString(TEXT("Property Type Navigator Test"))).ClientSize(FVector2D(800, 900))[View];
	FSlateApplication::Get().AddWindow(Window);
	return Window;
}

int32 CountInlineButtons(const TSharedRef<SWidget>& Widget)
{
	int32 Count = 0;
	for (const TSharedRef<FTagMetaData>& Tag : Widget->GetAllMetaData<FTagMetaData>())
	{
		if (Tag->Tag == TEXT("PropertyTypeNavigator.InlineButton")) { ++Count; }
	}
	FChildren* Children = Widget->GetAllChildren();
	for (int32 Index = 0; Index < Children->Num(); ++Index) { Count += CountInlineButtons(Children->GetChildAt(Index)); }
	return Count;
}

void CollectWidgets(const TSharedRef<SWidget>& Widget, FName Type, TArray<TSharedRef<SWidget>>& Widgets)
{
	if (Widget->GetType() == Type) { Widgets.Add(Widget); }
	FChildren* Children = Widget->GetAllChildren();
	for (int32 Index = 0; Index < Children->Num(); ++Index) { CollectWidgets(Children->GetChildAt(Index), Type, Widgets); }
}

TArray<FString> CollectTexts(const TSharedRef<SWidget>& Widget)
{
	TArray<TSharedRef<SWidget>> Blocks;
	CollectWidgets(Widget, TEXT("STextBlock"), Blocks);
	TArray<FString> Texts;
	for (const TSharedRef<SWidget>& Block : Blocks) { Texts.Add(StaticCastSharedRef<STextBlock>(Block)->GetText().ToString()); }
	return Texts;
}

class FAlternateObjectCustomization final : public IPropertyTypeCustomization
{
public:
	static TSharedRef<IPropertyTypeCustomization> MakeInstance() { return MakeShared<FAlternateObjectCustomization>(); }
	virtual void CustomizeHeader(TSharedRef<IPropertyHandle> Handle, FDetailWidgetRow& Row, IPropertyTypeCustomizationUtils&) override
	{
		Row.NameContent()[Handle->CreatePropertyNameWidget()].ValueContent()[Handle->CreatePropertyValueWidget()];
	}
	virtual void CustomizeChildren(TSharedRef<IPropertyHandle>, IDetailChildrenBuilder&, IPropertyTypeCustomizationUtils&) override {}
};

struct FWindowRun
{
	TSharedPtr<FSettingsRestore> Settings = MakeShared<FSettingsRestore>();
	TStrongObjectPtr<UPTNTestHolder> Object = MakeHolder();
	TSharedPtr<IDetailsView> View;
	TSharedPtr<IDetailsView> OtherView;
	TSharedPtr<SWindow> Window;
	TSharedPtr<SWindow> OtherWindow;
	TSharedPtr<IPropertyHandle> ArrayHandle;
	FDelegateHandle Observer;
	// Rows built since the last ForceRefresh. Replayed through the delegate to count this plugin's row buttons, because
	// a multicast delegate calls the newest binding first and the observer itself never sees the plugin's button.
	TArray<FOnGenerateGlobalRowExtensionArgs> RowArgs;
	bool bReplaying = false;
	int32 Frames = 0;
	int32 Step = 0;
	float InitialWidth = 0.f;

	static void Observe(const TSharedRef<FWindowRun>& Run)
	{
		FPropertyEditorModule& Editor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		// Weak: the destructor removes the binding and restores the settings.
		Run->Observer = Editor.GetGlobalRowExtensionDelegate().AddLambda(
			[WeakRun = TWeakPtr<FWindowRun>(Run)](const FOnGenerateGlobalRowExtensionArgs& Args, TArray<FPropertyRowExtensionButton>&)
			{
				TSharedPtr<FWindowRun> Pinned = WeakRun.Pin();
				if (!Pinned.IsValid() || Pinned->bReplaying || !Args.PropertyHandle.IsValid() || !Args.PropertyHandle->IsValidHandle()) { return; }
				Pinned->RowArgs.Add(Args);
				if (Args.PropertyHandle->GetProperty() && Args.PropertyHandle->GetProperty()->GetFName() == TEXT("DeclaredAsObjectArray") && Args.PropertyHandle->AsArray().IsValid())
				{
					Pinned->ArrayHandle = Args.PropertyHandle;
				}
			});
	}

	void Refresh()
	{
		RowArgs.Reset();
		View->ForceRefresh();
		if (OtherView.IsValid()) { OtherView->ForceRefresh(); }
	}

	// Number of instanced object rows in the view, and how many of them get the row button.
	void CountRowButtons(const TSharedPtr<IDetailsView>& InView, int32& OutRows, int32& OutButtons)
	{
		OutRows = 0;
		OutButtons = 0;
		TGuardValue<bool> Guard(bReplaying, true);
		FPropertyEditorModule& Editor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		for (const FOnGenerateGlobalRowExtensionArgs& Args : RowArgs)
		{
			TSharedPtr<IDetailTreeNode> Node = Args.OwnerTreeNode.Pin();
			const FProperty* Property = Args.PropertyHandle->IsValidHandle() ? Args.PropertyHandle->GetProperty() : nullptr;
			if (!Node.IsValid() || Node->GetNodeDetailsViewSharedPtr() != InView || CastField<FObjectProperty>(Property) == nullptr
				|| CastField<FClassProperty>(Property) != nullptr) { continue; }
			++OutRows;
			TArray<FPropertyRowExtensionButton> Buttons;
			Editor.GetGlobalRowExtensionDelegate().Broadcast(Args, Buttons);
			for (const FPropertyRowExtensionButton& Button : Buttons)
			{
				if (Button.Label.Get().EqualTo(GetRowButtonLabel())) { ++OutButtons; }
			}
		}
	}

	// Position of the row button when the toolbar already holds one button, as it does with Reset to Default.
	int32 FindRowButton(FName PropertyName)
	{
		TGuardValue<bool> Guard(bReplaying, true);
		FPropertyEditorModule& Editor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");
		for (const FOnGenerateGlobalRowExtensionArgs& Args : RowArgs)
		{
			const FProperty* Property = Args.PropertyHandle->IsValidHandle() ? Args.PropertyHandle->GetProperty() : nullptr;
			if (!Args.OwnerTreeNode.IsValid() || Property == nullptr || Property->GetFName() != PropertyName) { continue; }
			TArray<FPropertyRowExtensionButton> Buttons;
			Buttons.AddDefaulted();
			Editor.GetGlobalRowExtensionDelegate().Broadcast(Args, Buttons);
			return Buttons.IndexOfByPredicate([](const FPropertyRowExtensionButton& Button) { return Button.Label.Get().EqualTo(GetRowButtonLabel()); });
		}
		return INDEX_NONE;
	}

	~FWindowRun()
	{
		if (Observer.IsValid())
		{
			if (FPropertyEditorModule* Editor = FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor"))
			{
				Editor->GetGlobalRowExtensionDelegate().Remove(Observer);
			}
		}
		if (Window.IsValid()) { FSlateApplication::Get().RequestDestroyWindow(Window.ToSharedRef()); }
		if (OtherWindow.IsValid()) { FSlateApplication::Get().RequestDestroyWindow(OtherWindow.ToSharedRef()); }
	}
};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNRowsTest, "PropertyTypeNavigator.Rows", UE::PTN::Tests::Flags)
bool FPTNRowsTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	FSettingsRestore Restore;
	TStrongObjectPtr<UPTNTestHolder> Holder = MakeHolder();
	Restore.Project->HideDefaultsOnlyChildrenPackages.Reset();
	Restore.User->bShowInlineButton = true;
	const FString Inline = GenerateTree(Holder.Get());
	Restore.User->bShowInlineButton = false;
	const FString Standard = GenerateTree(Holder.Get());
	if (Inline != Standard) { AddError(FString::Printf(TEXT("Rows differ. Inline:\n%s\nStandard:\n%s"), *Inline, *Standard)); }
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNChildrenTest, "PropertyTypeNavigator.Children", UE::PTN::Tests::Flags)
bool FPTNChildrenTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	FSettingsRestore Restore;
	TStrongObjectPtr<UPTNTestHolder> Holder = MakeHolder();
	// Hiding works the same with and without the inline button.
	for (const bool bInline : {true, false})
	{
		Restore.User->bShowInlineButton = bInline;
		Restore.Project->HideDefaultsOnlyChildrenPackages.Reset();
		const FString All = GenerateTree(Holder.Get());

		// A package that declares none of the children must not change anything.
		Restore.Project->HideDefaultsOnlyChildrenPackages = {TEXT("/Script/Engine")};
		const FString Unrelated = GenerateTree(Holder.Get());
		if (Unrelated != All) { AddError(FString::Printf(TEXT("An unrelated package changed the rows. Before:\n%s\nAfter:\n%s"), *All, *Unrelated)); }

		// Only the DefaultsOnly rows disappear, along with the category that contains nothing else.
		Restore.Project->HideDefaultsOnlyChildrenPackages = {TEXT("/Script/PropertyTypeNavigator")};
		const FString Hidden = GenerateTree(Holder.Get());
		TArray<FString> Lines;
		All.ParseIntoArrayLines(Lines);
		FString Expected;
		int32 NumRemoved = 0;
		int32 NumRemovedCategories = 0;
		for (int32 Index = 0; Index < Lines.Num(); ++Index)
		{
			// The category row comes directly before its only child.
			const bool bCategoryOfHiddenOnly = Lines.IsValidIndex(Index + 1) && Lines[Index + 1].Contains(TEXT("DefaultsOnlyAlone"));
			if (bCategoryOfHiddenOnly) { ++NumRemovedCategories; }
			if (bCategoryOfHiddenOnly || Lines[Index].Contains(TEXT("DefaultsOnly"))) { ++NumRemoved; continue; }
			Expected += Lines[Index] + TEXT("\n");
		}
		if (NumRemoved == 0 || NumRemovedCategories == 0 || Hidden != Expected)
		{
			AddError(FString::Printf(TEXT("Inline=%d, removed rows=%d categories=%d. Expected:\n%s\nGot:\n%s"), bInline, NumRemoved, NumRemovedCategories, *Expected, *Hidden));
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNMenuTest, "PropertyTypeNavigator.Menu", UE::PTN::Tests::WindowFlags)
bool FPTNMenuTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	// Right-clicks every row and reads the menu that opens.
	TSharedRef<FWindowRun> Run = MakeShared<FWindowRun>();
	Run->Settings->User->bShowInlineButton = true;
	Run->Settings->User->bShowContextMenu = true;
	Run->Settings->User->bIncludeClassReferences = true;
	Run->Object->ClassValue = UPTNTestBase::StaticClass();
	Run->Object->StructValue.InitializeAs<FPTNTestStruct>();
	Run->Object->StructValue.GetMutable<FPTNTestStruct>().StructClass = UPTNTestDerived::StaticClass();
	Run->View = MakeView(Run->Object.Get());
	Run->Window = Show(Run->View.ToSharedRef());
	// Only rows that fit in the window are built.
	Run->Window->Resize(FVector2D(800, 2000));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run]()
	{
		if (++Run->Frames < 15) { return false; }
		const FString Base = UPTNTestBase::StaticClass()->GetDisplayNameText().ToString();
		const FString Derived = UPTNTestDerived::StaticClass()->GetDisplayNameText().ToString();
		const FString Struct = FPTNTestStruct::StaticStruct()->GetDisplayNameText().ToString();
		const TArray<FString> Types = {Base, Derived, Struct};
		// Every other row, including the array itself and the categories, must not have the entry.
		const TMap<FString, FString> Expected = {
			{TEXT("Declared as Object"), Derived}, {TEXT("Nested"), Base}, {TEXT("Typed Value"), Base},
			{TEXT("Class Value"), Base}, {TEXT("Struct Value"), Struct}, {TEXT("Struct Class"), Derived}};

		TArray<TSharedRef<SWidget>> Rows;
		CollectWidgets(Run->Window.ToSharedRef(), TEXT("SDetailSingleItemRow"), Rows);
		CollectWidgets(Run->Window.ToSharedRef(), TEXT("SDetailCategoryTableRow"), Rows);
		int32 NumFound = 0;
		int32 NumElements = 0;
		for (const TSharedRef<SWidget>& Row : Rows)
		{
			const TArray<FString> RowTexts = CollectTexts(Row);
			const FString RowName = RowTexts.IsEmpty() ? FString() : RowTexts[0];
			const bool bElement = RowTexts.ContainsByPredicate([](const FString& Text) { return Text.Contains(TEXT("[")); });
			NumElements += bElement ? 1 : 0;
			const FString ExpectedType = bElement ? Base : Expected.FindRef(RowName);

			const FVector2D Position = Row->GetCachedGeometry().GetAbsolutePosition();
			Row->OnMouseButtonUp(Row->GetCachedGeometry(), FPointerEvent(0, Position, Position, TSet<FKey>(), EKeys::RightMouseButton, 0.f, FModifierKeysState()));
			// The menu opens as a child window.
			const TArray<TSharedRef<SWindow>>& MenuWindows = Run->Window->GetChildWindows();
			if (MenuWindows.IsEmpty()) { AddError(FString::Printf(TEXT("No menu for row '%s'"), *RowName)); continue; }
			FString FoundType;
			for (const FString& Text : CollectTexts(MenuWindows.Last()))
			{
				for (const FString& Type : Types) { if (Text.Contains(Type)) { FoundType += Type; } }
			}
			FSlateApplication::Get().DismissAllMenus();
			if (FoundType != ExpectedType) { AddError(FString::Printf(TEXT("Row '%s': expected '%s', got '%s'"), *RowName, *ExpectedType, *FoundType)); }
			NumFound += ExpectedType.IsEmpty() ? 0 : 1;
		}
		TestEqual(TEXT("Array elements"), NumElements, 1);
		TestEqual(TEXT("Supported rows"), NumFound, Expected.Num() + 1);
		TestTrue(TEXT("Other rows"), Rows.Num() > NumFound);
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNNoDuplicateTest, "PropertyTypeNavigator.NoDuplicate", UE::PTN::Tests::WindowFlags)
bool FPTNNoDuplicateTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	TSharedRef<FWindowRun> Run = MakeShared<FWindowRun>();
	Run->Settings->User->bShowInlineButton = true;
	Run->Settings->User->bShowRowButton = true;
	FWindowRun::Observe(Run);
	Run->View = MakeView(Run->Object.Get());
	Run->Window = Show(Run->View.ToSharedRef());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run]()
	{
		// Let the array change settle, rebuild every row, then inspect the result.
		++Run->Frames;
		if (Run->Frames == 5) { Run->Refresh(); }
		if (Run->Frames < 15) { return false; }
		Run->Frames = 0;

		// DeclaredAsObject, its Nested child, TypedValue, and the array elements.
		const int32 Expected = 3 + Run->Object->DeclaredAsObjectArray.Num();
		const int32 Inline = CountInlineButtons(Run->Window.ToSharedRef());
		int32 Rows = 0;
		int32 RowButtons = 0;
		Run->CountRowButtons(Run->View, Rows, RowButtons);
		if (Rows != Expected || Inline != Expected || RowButtons != 0)
		{
			AddError(FString::Printf(TEXT("Step %d: expected rows=%d inline=%d right=0, got rows=%d inline=%d right=%d"), Run->Step, Expected, Expected, Rows, Inline, RowButtons));
		}

		TSharedPtr<IPropertyHandleArray> Array = Run->ArrayHandle.IsValid() ? Run->ArrayHandle->AsArray() : nullptr;
		if (!Array.IsValid()) { AddError(TEXT("Array handle missing")); return true; }
		int32 ExpectedNum = 0;
		switch (Run->Step++)
		{
		case 0: Array->AddItem(); ExpectedNum = 2; break;
		case 1: Array->MoveElementTo(0, 1); ExpectedNum = 2; break;
		case 2: Array->DeleteItem(0); ExpectedNum = 1; break;
		default: return true;
		}
		if (Run->Object->DeclaredAsObjectArray.Num() != ExpectedNum)
		{
			AddError(FString::Printf(TEXT("Step %d: expected %d array elements, got %d"), Run->Step, ExpectedNum, Run->Object->DeclaredAsObjectArray.Num()));
		}
		return false;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNTwoViewsTest, "PropertyTypeNavigator.TwoViews", UE::PTN::Tests::WindowFlags)
bool FPTNTwoViewsTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	TSharedRef<FWindowRun> Run = MakeShared<FWindowRun>();
	Run->Settings->User->bShowInlineButton = true;
	Run->Settings->User->bShowRowButton = true;
	Run->View = MakeView(Run->Object.Get());
	Run->OtherView = MakeView(Run->Object.Get());
	Run->OtherView->RegisterInstancedCustomPropertyTypeLayout(TEXT("Object"), FOnGetPropertyTypeCustomizationInstance::CreateStatic(&FAlternateObjectCustomization::MakeInstance));
	FWindowRun::Observe(Run);
	Run->Window = Show(Run->View.ToSharedRef());
	Run->OtherWindow = Show(Run->OtherView.ToSharedRef());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run]()
	{
		++Run->Frames;
		if (Run->Frames == 5) { Run->Refresh(); }
		if (Run->Frames < 15) { return false; }
		const int32 FirstInline = CountInlineButtons(Run->Window.ToSharedRef());
		const int32 SecondInline = CountInlineButtons(Run->OtherWindow.ToSharedRef());
		int32 FirstRows = 0, FirstButtons = 0, SecondRows = 0, SecondButtons = 0;
		Run->CountRowButtons(Run->View, FirstRows, FirstButtons);
		Run->CountRowButtons(Run->OtherView, SecondRows, SecondButtons);
		if (FirstRows == 0 || FirstInline != FirstRows || FirstButtons != 0 || SecondRows == 0 || SecondInline != 0 || SecondButtons != SecondRows)
		{
			AddError(FString::Printf(TEXT("Expected every row to have one button: inline in the first view, right end in the second. Got first rows=%d inline=%d right=%d, second rows=%d inline=%d right=%d"),
				FirstRows, FirstInline, FirstButtons, SecondRows, SecondInline, SecondButtons));
		}
		return true;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNSettingsTest, "PropertyTypeNavigator.Settings", UE::PTN::Tests::WindowFlags)
bool FPTNSettingsTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	// Changes each setting the way the settings panel does, and checks that an open view follows without being refreshed here.
	TSharedRef<FWindowRun> Run = MakeShared<FWindowRun>();
	UPTNSettings* User = Run->Settings->User;
	User->bShowInlineButton = true;
	User->bShowRowButton = true;
	User->bAutoWidenRightColumn = false;
	Run->Settings->Project->HideDefaultsOnlyChildrenPackages.Reset();
	FWindowRun::Observe(Run);
	Run->View = MakeView(Run->Object.Get());
	Run->Window = Show(Run->View.ToSharedRef());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run, User]()
	{
		if (++Run->Frames < 10) { return false; }
		Run->Frames = 0;

		const int32 Inline = CountInlineButtons(Run->Window.ToSharedRef());
		int32 Rows = 0, RowButtons = 0, DefaultsOnly = 0;
		Run->CountRowButtons(Run->View, Rows, RowButtons);
		for (const FOnGenerateGlobalRowExtensionArgs& Args : Run->RowArgs)
		{
			const FProperty* Property = Args.OwnerTreeNode.IsValid() && Args.PropertyHandle->IsValidHandle() ? Args.PropertyHandle->GetProperty() : nullptr;
			if (Property && Property->GetFName() == TEXT("DefaultsOnly")) { ++DefaultsOnly; }
		}

		// 0: inline button on, 1: package configured, 2: package removed, 3: inline button off, 4: package configured again, 5: row button off as well.
		const int32 Step = Run->Step++;
		const bool bInlineExpected = Step <= 2;
		const bool bRowExpected = Step == 3 || Step == 4;
		const bool bDefaultsOnlyExpected = Step != 1 && Step < 4;
		if (Rows == 0 || Inline != (bInlineExpected ? Rows : 0) || RowButtons != (bRowExpected ? Rows : 0) || (DefaultsOnly > 0) != bDefaultsOnlyExpected)
		{
			AddError(FString::Printf(TEXT("Step %d: rows=%d inline=%d (expected on=%d) right=%d (expected on=%d) DefaultsOnly rows=%d (expected shown=%d)"),
				Step, Rows, Inline, bInlineExpected, RowButtons, bRowExpected, DefaultsOnly, bDefaultsOnlyExpected));
		}

		UDeveloperSettings* Changed = User;
		switch (Step)
		{
		case 0: Run->Settings->Project->HideDefaultsOnlyChildrenPackages.Add(TEXT("/Script/PropertyTypeNavigator")); Changed = Run->Settings->Project; break;
		case 1: Run->Settings->Project->HideDefaultsOnlyChildrenPackages.Reset(); Changed = Run->Settings->Project; break;
		case 2: User->bShowInlineButton = false; break;
		case 3: Run->Settings->Project->HideDefaultsOnlyChildrenPackages.Add(TEXT("/Script/PropertyTypeNavigator")); Changed = Run->Settings->Project; break;
		case 4: User->bShowRowButton = false; break;
		default: return true;
		}
		Run->RowArgs.Reset();
		FPropertyChangedEvent Event(nullptr);
		Changed->PostEditChangeProperty(Event);
		return false;
	}));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPTNWidthTest, "PropertyTypeNavigator.Width", UE::PTN::Tests::WindowFlags)
bool FPTNWidthTest::RunTest(const FString&)
{
	using namespace UE::PTN::Tests;
	TSharedRef<FWindowRun> Run = MakeShared<FWindowRun>();
	Run->Object->DeclaredAsObject = nullptr;
	Run->Object->DeclaredAsObjectArray.Reset();
	Run->Object->TypedValue = nullptr;
	Run->Object->ClassValue = nullptr;
	Run->Settings->User->bShowInlineButton = false;
	Run->Settings->User->bShowRowButton = true;
	Run->Settings->User->bAutoWidenRightColumn = true;
	Run->View = MakeView(Run->Object.Get());
	Run->InitialWidth = Run->View->GetRightColumnMinWidth();
	FWindowRun::Observe(Run);
	Run->Window = Show(Run->View.ToSharedRef());
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run]()
	{
		if (++Run->Frames < 10) { return false; }
		Run->Frames = 0;
		const float Difference = Run->View->GetRightColumnMinWidth() - Run->InitialWidth;
		const float Expected = Run->Step == 0 ? 0.f : 22.f;
		if (!FMath::IsNearlyEqual(Difference, Expected))
		{
			AddError(FString::Printf(TEXT("Width step %d: expected +%.1f, got +%.1f"), Run->Step, Expected, Difference));
		}
		// After Reset to Default while the column is narrow, before it once there is room for both.
		TestEqual(FString::Printf(TEXT("Button position in step %d"), Run->Step), Run->FindRowButton(TEXT("ClassValue")), Run->Step == 0 ? 1 : 0);
		if (Run->Step++ == 0)
		{
			Run->Object->ClassValue = UPTNTestBase::StaticClass();
			Run->View->ForceRefresh();
			return false;
		}
		return Run->Step > 2;
	}));
	return true;
}
#endif
