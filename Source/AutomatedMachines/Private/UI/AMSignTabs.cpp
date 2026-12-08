#include "UI/AMSignTabs.h"
#include "Automation/AMResearch.h"
#include "AutomatedMachinesModule.h"
#include "UI/AMUIHelpers.h"
#include "Automation/AMAutomationSubsystem.h"
#include "Automation/AMSign.h"
#include "Automation/AMLight.h"
#include "Automation/AMBelt.h"
#include "Buildables/FGBuildableSplitterSmart.h"
#include "Buildables/FGBuildableLightSource.h"
#include "Net/AMRemoteCallObject.h"
#include "Buildables/FGBuildableWidgetSign.h"
#include "FGSignTypes.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/EditableText.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Slider.h"
#include "Components/ListView.h"
#include "Components/PanelWidget.h"
#include "Components/PanelSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Styling/SlateBrush.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* const AMST_FrameClass = TEXT("Widget_Window_DarkMode_C");
	const FName AMST_TabsProperty(TEXT("mTabs"));
	const FName AMST_TabsContainerProperty(TEXT("Widget_TabsContainer"));
	const FName AMST_ButtonsPanelProperty(TEXT("mContainer"));
	const FName AMST_SignProperty(TEXT("mSign"));
	const FName AMST_SignDataProperty(TEXT("mSignData"));
	const FName AMST_SetSignDataFunction(TEXT("Set Sign Data"));
	const TCHAR* const AMST_AddTitle = TEXT("+ Auto Settings");
	/** The sign designer open on this game instance (there is one window at a time). */
	TWeakObjectPtr<UAMSignTabs> AMST_Open;

	const TCHAR* const AMST_TabIconPath = TEXT("/AutomatedMachines/Icons/T_AM_TabIcon.T_AM_TabIcon");

	UObject* AMST_GetObject(const UObject* Owner, FName Name)
	{
		const FObjectPropertyBase* Property = Owner ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
		return Property ? Property->GetObjectPropertyValue_InContainer(Owner) : nullptr;
	}

	bool AMST_Call(UObject* Target, FName FunctionName, TFunctionRef<void(UFunction*, uint8*)> Fill)
	{
		UFunction* Function = Target ? Target->FindFunction(FunctionName) : nullptr;
		if (!Function)
		{
			UE_LOG(LogAutomatedMachines, Warning, TEXT("Sign designs: function %s not found on %s"),
				*FunctionName.ToString(), Target ? *Target->GetClass()->GetName() : TEXT("null"));
			return false;
		}
		TArray<uint8> Params;
		Params.SetNumZeroed(FMath::Max<int32>(Function->ParmsSize, 1));
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Params.GetData());
		}
		Fill(Function, Params.GetData());
		Target->ProcessEvent(Function, Params.GetData());
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Params.GetData());
		}
		return true;
	}

	void AMST_CallNoParams(UObject* Target, FName FunctionName)
	{
		AMST_Call(Target, FunctionName, [](UFunction*, uint8*) {});
	}

	/** Sets the first parameter of the given field type (FText for SetTitle, an object for SetIcon / SetActiveButton). */
	template <typename TProperty, typename TValue>
	void AMST_CallWith(UObject* Target, FName FunctionName, const TValue& Value)
	{
		AMST_Call(Target, FunctionName, [&Value](UFunction* Function, uint8* Params)
		{
			for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				if (const TProperty* Param = CastField<TProperty>(*It))
				{
					Param->SetPropertyValue_InContainer(Params, Value);
					break;
				}
			}
		});
	}

	void AMST_CallWithObject(UObject* Target, FName FunctionName, UObject* Value)
	{
		AMST_Call(Target, FunctionName, [Value](UFunction* Function, uint8* Params)
		{
			for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
			{
				if (const FObjectPropertyBase* Param = CastField<FObjectPropertyBase>(*It))
				{
					Param->SetObjectPropertyValue_InContainer(Params, Value);
					break;
				}
			}
		});
	}

	/**
	 * Calls a splitter window function with one TArray<FSplitterSortRule> parameter: gives it InRules
	 * (Populate Rules) and / or reads OutRules from it (Generate Rules Array).
	 */
	bool AMST_CallRules(UObject* Target, FName FunctionName, const TArray<FSplitterSortRule>* InRules, TArray<FSplitterSortRule>* OutRules)
	{
		UFunction* Function = Target ? Target->FindFunction(FunctionName) : nullptr;
		if (!Function)
		{
			return false;
		}
		TArray<uint8> Params;
		Params.SetNumZeroed(FMath::Max<int32>(Function->ParmsSize, 1));
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->InitializeValue_InContainer(Params.GetData());
		}
		bool bOk = false;
		const FArrayProperty* ArrayParam = nullptr;
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			const FArrayProperty* Candidate = CastField<FArrayProperty>(*It);
			const FStructProperty* Inner = Candidate ? CastField<FStructProperty>(Candidate->Inner) : nullptr;
			if (Inner && Inner->Struct == FSplitterSortRule::StaticStruct())
			{
				ArrayParam = Candidate;
				break;
			}
		}
		if (ArrayParam)
		{
			TArray<FSplitterSortRule>* Array = ArrayParam->ContainerPtrToValuePtr<TArray<FSplitterSortRule>>(Params.GetData());
			if (InRules)
			{
				*Array = *InRules;
			}
			Target->ProcessEvent(Function, Params.GetData());
			if (OutRules)
			{
				*OutRules = *Array;
			}
			bOk = true;
		}
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			It->DestroyValue_InContainer(Params.GetData());
		}
		return bOk;
	}

	/**
	 * Empties the lists of the three output widgets of a splitter window: its Populate Rules adds to
	 * them (each switch of rows added the default rule again).
	 */
	void AMST_ClearSplitterLists(UObject* Window)
	{
		for (const TCHAR* WidgetName : { TEXT("mSmartLeft"), TEXT("mSmartCenter"), TEXT("mSmartRight") })
		{
			UObject* Output = AMST_GetObject(Window, FName(WidgetName));
			if (!Output)
			{
				continue;
			}
			if (const FArrayProperty* Descriptors = FindFProperty<FArrayProperty>(Output->GetClass(), TEXT("mDescriptorListObjects")))
			{
				FScriptArrayHelper Helper(Descriptors, Descriptors->ContainerPtrToValuePtr<void>(Output));
				Helper.EmptyValues();
			}
			UObject* PartsList = AMST_GetObject(Output, TEXT("mProgrammableSplitterSettings"));
			if (UListView* List = Cast<UListView>(AMST_GetObject(PartsList, TEXT("mProgrammableRuleList"))))
			{
				List->ClearListItems();
			}
			// (Not the picker's own list, in mSmartSplitterRule: clearing that left the item picker empty.)
		}
	}

	/**
	 * Moves one input's lever of the merger window to a priority. SetPriority only sets the number: the
	 * lever, its label and the machine follow the slider's own change event, so we set the slider and
	 * call that event (the other way round if the number did not come out right).
	 */
	void AMST_SetMergerPriority(UObject* Rule, int32 Priority)
	{
		AMST_CallWith<FIntProperty>(Rule, TEXT("SetPriority"), Priority);
		USlider* Slider = Cast<USlider>(AMST_GetObject(Rule, TEXT("Slider")));
		const FIntProperty* PriorityProperty = FindFProperty<FIntProperty>(Rule->GetClass(), TEXT("mPriority"));
		UFunction* Changed = Rule->FindFunction(TEXT("BndEvt__BPW_PriorityMergerRule_Slider_81_K2Node_ComponentBoundEvent_0_OnFloatValueChangedEvent__DelegateSignature"));
		if (!Slider || !PriorityProperty || !Changed)
		{
			UE_LOG(LogAutomatedMachines, Warning, TEXT("Merger lever: slider %d, priority %d, event %d"), Slider ? 1 : 0, PriorityProperty ? 1 : 0, Changed ? 1 : 0);
			return;
		}
		const float Min = Slider->GetMinValue();
		const float Max = Slider->GetMaxValue();
		const float Candidates[2] = { FMath::Clamp(static_cast<float>(Priority), Min, Max), Max + Min - FMath::Clamp(static_cast<float>(Priority), Min, Max) };
		for (const float Value : Candidates)
		{
			Slider->SetValue(Value);
			float Param = Value;
			Rule->ProcessEvent(Changed, &Param);
			if (PriorityProperty->GetPropertyValue_InContainer(Rule) == Priority)
			{
				UE_LOG(LogAutomatedMachines, Log, TEXT("Merger lever: priority %d is slider %.2f (range %.2f..%.2f)"), Priority, Value, Min, Max);
				return;
			}
		}
		UE_LOG(LogAutomatedMachines, Warning, TEXT("Merger lever: no slider value gave priority %d (range %.2f..%.2f, has %d)"), Priority, Min, Max,
			PriorityProperty->GetPropertyValue_InContainer(Rule));
	}

	/** The three rule widgets of the merger window. */
	const TCHAR* const AMST_MergerRuleWidgets[] = { TEXT("mPriorityLeft"), TEXT("mPriorityCenter"), TEXT("mPriorityRight") };

	FTextProperty* AMST_FindTextField(const UScriptStruct* Struct)
	{
		for (TFieldIterator<FProperty> It(Struct); It; ++It)
		{
			if (FTextProperty* TextProperty = CastField<FTextProperty>(*It))
			{
				return TextProperty;
			}
		}
		return nullptr;
	}
}

void UAMSignTabHandler::OnTabClicked()
{
	if (Owner)
	{
		Owner->SelectTab(Index);
	}
}

// These change the tab buttons or close the picker: on the next tick, not inside their own click.
void UAMSignTabHandler::OnRemoveClicked()
{
	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	if (World)
	{
		TWeakObjectPtr<UAMSignTabs> WeakOwner(Owner);
		const int32 RemoveIndex = Index;
		World->GetTimerManager().SetTimerForNextTick([WeakOwner, RemoveIndex]()
		{
			if (UAMSignTabs* Tabs = WeakOwner.Get())
			{
				Tabs->RemoveDesign(RemoveIndex);
			}
		});
	}
}

void UAMSignTabHandler::OnAlarmChosen()
{
	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	if (World)
	{
		TWeakObjectPtr<UAMSignTabs> WeakOwner(Owner);
		const FString Chosen = Alarm;
		World->GetTimerManager().SetTimerForNextTick([WeakOwner, Chosen]()
		{
			if (UAMSignTabs* Tabs = WeakOwner.Get())
			{
				Tabs->AddDesign(Chosen);
			}
		});
	}
}

void UAMSignTabs::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		mLayer = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("AMSignLayer"));
		mLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		WidgetTree->RootWidget = mLayer;
	}
	// Visible but click-through (empty unless the picker is open): a collapsed widget has no size,
	// and the picker is placed from this widget's geometry.
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}

void UAMSignTabs::NativeConstruct()
{
	Super::NativeConstruct();
	// No side list until "Automated Machines" is researched in the MAM.
	if (!AMResearch::IsAutomationUnlocked(this))
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	bSetUp = false;
	mSetupTries = 0;
	// Over the whole page (for the picker), but hidden.
	if (UCanvasPanelSlot* PageSlot = Cast<UCanvasPanelSlot>(Slot))
	{
		PageSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		PageSlot->SetOffsets(FMargin(0.f));
		PageSlot->SetZOrder(1000);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UAMSignTabs::Setup));
		World->GetTimerManager().SetTimer(mWatchTimer, this, &UAMSignTabs::Watch, 0.25f, true);
	}
}

void UAMSignTabs::Watch()
{
	// Closed with Escape (GitHub #5, 7 Dec 2026): the game hides the window and keeps it for the next time,
	// without destroying it, so NativeDestruct (the X) never saved the last edits. Save when it goes off screen.
	const UUserWidget* Host = GetHostWindow();
	const bool bOpen = Host && Host->IsVisible() && (Host->IsInViewport() || Host->GetParent() != nullptr) && IsVisible();
	if (bWasOpen && !bOpen)
	{
		SaveOnClose(TEXT("hidden"));
	}
	bWasOpen = bOpen;
	if (!bOpen)
	{
		return;
	}
	UpdateListHeight();
	if (bSetUp && GetTarget() != mSetupTarget.Get())
	{
		// The window now edits another sign: its designs, not the last sign's.
		UE_LOG(LogAutomatedMachines, Log, TEXT("Sign designs: the window shows another sign, setting up again"));
		bSetUp = false;
		mSetupTries = 0;
		Setup();
	}
}

void UAMSignTabs::SaveOnClose(const TCHAR* How)
{
	// The window still edits the building it was set up for (not yet another one; none counts: the game may
	// clear it before we hear about the close).
	const UObject* Target = GetTarget();
	if (!bSetUp || !mSetupTarget.IsValid() || (Target && Target != mSetupTarget.Get()))
	{
		return;
	}
	CaptureEditor();
	if (NumSlots() > 0 || bHadDesigns)
	{
		UE_LOG(LogAutomatedMachines, Log, TEXT("Side list: window %s, saving %s"), How, *GetNameSafe(mSetupTarget.Get()));
		SendDesigns();
	}
}

void UAMSignTabs::RestoreWindowTabs()
{
	UObject* Frame = GetWindowFrame();
	FArrayProperty* TabsProperty = Frame ? FindFProperty<FArrayProperty>(Frame->GetClass(), AMST_TabsProperty) : nullptr;
	if (TabsProperty)
	{
		FScriptArrayHelper Tabs(TabsProperty, TabsProperty->ContainerPtrToValuePtr<void>(Frame));
		if (Tabs.Num() > 1)
		{
			Tabs.Resize(1);
		}
	}
	mBoundButtons.Reset();
}

void UAMSignTabs::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(mWatchTimer);
	}
	ClosePicker();
	SaveOnClose(TEXT("closed"));
	RestoreWindowTabs();
	// Our list out of the window (it may be reused for another building).
	if (mSidePanel)
	{
		mSidePanel->RemoveFromParent();
	}
	bSetUp = false;
	mSetupTarget = nullptr;
	if (AMST_Open.Get() == this)
	{
		AMST_Open = nullptr;
	}
	Super::NativeDestruct();
}

bool UAMSignTabs::CopyOpenEditor(const AFGBuildableWidgetSign* Sign, UObject* ClipboardSettings)
{
	const UAMSignTabs* Open = AMST_Open.Get();
	if (!Open || !Open->bSetUp || !Sign || Open->mSetupTarget.Get() != Sign || !ClipboardSettings)
	{
		return false;
	}
	const UUserWidget* Host = Open->GetHostWindow();
	const FStructProperty* EditorData = Host ? FindFProperty<FStructProperty>(Host->GetClass(), AMST_SignDataProperty) : nullptr;
	const FStructProperty* CopiedData = FindFProperty<FStructProperty>(ClipboardSettings->GetClass(), TEXT("mPrefabSignData"));
	if (!EditorData || !CopiedData || EditorData->Struct != CopiedData->Struct)
	{
		UE_LOG(LogAutomatedMachines, Warning, TEXT("Sign Copy Settings: the editor's design could not be copied (no mSignData / mPrefabSignData)"));
		return false;
	}
	EditorData->Struct->CopyScriptStruct(CopiedData->ContainerPtrToValuePtr<void>(ClipboardSettings), EditorData->ContainerPtrToValuePtr<void>(Host));
	UE_LOG(LogAutomatedMachines, Log, TEXT("Sign Copy Settings: copied the design open in the editor (tab %d)"), Open->mSelected);
	return true;
}

namespace
{
	/** "3 texts: Title='IRON' Line1='' ..." of a sign design, for the log. */
	FString AMST_DescribeTexts(const FPrefabSignData& Data)
	{
		FString Out = FString::Printf(TEXT("%d texts:"), Data.TextElementData.Num());
		for (const TPair<FString, FString>& Text : Data.TextElementData)
		{
			Out += FString::Printf(TEXT(" %s='%s'"), *Text.Key, *Text.Value.Left(24));
		}
		return Out;
	}

	/** The sign clipboard objects (with mPrefabSignData) in a player state's factory clipboard. */
	TArray<UObject*> AMST_SignClipboards(UObject* PlayerState)
	{
		TArray<UObject*> Found;
		const FMapProperty* MapProperty = PlayerState ? FindFProperty<FMapProperty>(PlayerState->GetClass(), TEXT("mFactoryClipboard")) : nullptr;
		const FObjectPropertyBase* ValueProperty = MapProperty ? CastField<FObjectPropertyBase>(MapProperty->ValueProp) : nullptr;
		if (!ValueProperty)
		{
			return Found;
		}
		FScriptMapHelper Map(MapProperty, MapProperty->ContainerPtrToValuePtr<void>(PlayerState));
		for (int32 Index = 0; Index < Map.GetMaxIndex(); ++Index)
		{
			if (!Map.IsValidIndex(Index))
			{
				continue;
			}
			UObject* Value = ValueProperty->GetObjectPropertyValue(Map.GetValuePtr(Index));
			const FStructProperty* DataProperty = Value ? FindFProperty<FStructProperty>(Value->GetClass(), TEXT("mPrefabSignData")) : nullptr;
			if (DataProperty && DataProperty->Struct == FPrefabSignData::StaticStruct())
			{
				Found.Add(Value);
			}
		}
		return Found;
	}

	const FPrefabSignData* AMST_ClipboardData(const UObject* Clipboard)
	{
		const FStructProperty* DataProperty = Clipboard ? FindFProperty<FStructProperty>(Clipboard->GetClass(), TEXT("mPrefabSignData")) : nullptr;
		return DataProperty && DataProperty->Struct == FPrefabSignData::StaticStruct() ? DataProperty->ContainerPtrToValuePtr<FPrefabSignData>(Clipboard) : nullptr;
	}
}

void UAMSignTabs::OnGameClipboardCopied(UObject* Object, UObject* PlayerState)
{
	const AFGBuildableWidgetSign* Sign = Cast<AFGBuildableWidgetSign>(Object);
	if (!Sign)
	{
		return;
	}
	for (UObject* Clipboard : AMST_SignClipboards(PlayerState))
	{
		if (const FPrefabSignData* Copied = AMST_ClipboardData(Clipboard))
		{
			UE_LOG(LogAutomatedMachines, Verbose, TEXT("Sign copied by the game (%s): %s"), *Sign->GetName(), *AMST_DescribeTexts(*Copied));
		}
		if (CopyOpenEditor(Sign, Clipboard))
		{
			if (const FPrefabSignData* Fixed = AMST_ClipboardData(Clipboard))
			{
				UE_LOG(LogAutomatedMachines, Verbose, TEXT("  now the editor's design: %s"), *AMST_DescribeTexts(*Fixed));
			}
		}
	}
}

void UAMSignTabs::OnGameClipboardPasted(UObject* Object, UObject* PlayerState)
{
	const AFGBuildableWidgetSign* Sign = Cast<AFGBuildableWidgetSign>(Object);
	if (!Sign)
	{
		return;
	}
	for (UObject* Clipboard : AMST_SignClipboards(PlayerState))
	{
		if (const FPrefabSignData* Pasted = AMST_ClipboardData(Clipboard))
		{
			UE_LOG(LogAutomatedMachines, Verbose, TEXT("Sign pasted by the game onto %s: %s"), *Sign->GetName(), *AMST_DescribeTexts(*Pasted));
		}
	}
	// What the editor holds a moment later (the window loads the pasted design itself).
	UAMSignTabs* Open = AMST_Open.Get();
	UWorld* World = Open ? Open->GetWorld() : nullptr;
	if (World && Open->mSetupTarget.Get() == Sign)
	{
		TWeakObjectPtr<UAMSignTabs> WeakOpen = Open;
		FTimerHandle Later;
		World->GetTimerManager().SetTimer(Later, FTimerDelegate::CreateLambda([WeakOpen]()
		{
			const UAMSignTabs* Tabs = WeakOpen.Get();
			const UUserWidget* Host = Tabs ? Tabs->GetHostWindow() : nullptr;
			const FStructProperty* DataProperty = Host ? FindFProperty<FStructProperty>(Host->GetClass(), AMST_SignDataProperty) : nullptr;
			if (DataProperty && DataProperty->Struct == FPrefabSignData::StaticStruct())
			{
				UE_LOG(LogAutomatedMachines, Log, TEXT("  the editor after the paste (tab %d): %s"), Tabs->mSelected,
					*AMST_DescribeTexts(*DataProperty->ContainerPtrToValuePtr<FPrefabSignData>(Host)));
			}
		}), 0.2f, false);
	}
}

UUserWidget* UAMSignTabs::GetHostWindow() const
{
	if (const UWidgetTree* Tree = Cast<UWidgetTree>(GetOuter()))
	{
		if (UUserWidget* Host = Cast<UUserWidget>(Tree->GetOuter()))
		{
			return Host;
		}
	}
	return GetTypedOuter<UUserWidget>();
}

UObject* UAMSignTabs::GetWindowFrame() const
{
	const UUserWidget* Host = GetHostWindow();
	if (!Host)
	{
		return nullptr;
	}
	for (TFieldIterator<FObjectPropertyBase> It(Host->GetClass()); It; ++It)
	{
		UObject* Value = It->GetObjectPropertyValue_InContainer(Host);
		if (Value && Value->GetClass()->GetName() == AMST_FrameClass)
		{
			return Value;
		}
	}
	return nullptr;
}

AFGBuildableWidgetSign* UAMSignTabs::GetSign() const
{
	return Cast<AFGBuildableWidgetSign>(AMST_GetObject(GetHostWindow(), AMST_SignProperty));
}

AFGBuildable* UAMSignTabs::GetTarget() const
{
	if (AFGBuildableWidgetSign* Sign = GetSign())
	{
		return Sign;
	}
	AFGBuildable* Light = Cast<AFGBuildable>(AMST_GetObject(GetHostWindow(), TEXT("mInteractObject")));
	return AMLight::IsLight(Light) || AMBelt::IsBelt(Light) ? Light : nullptr;
}

int32 UAMSignTabs::NumSlots() const
{
	return bBeltMode ? mBelts.Num() : bLightMode ? mLights.Num() : mDesigns.Num();
}

FString UAMSignTabs::SlotEvent(int32 SlotIndex) const
{
	if (bBeltMode)
	{
		return mBelts.IsValidIndex(SlotIndex) ? mBelts[SlotIndex].Event : FString();
	}
	if (bLightMode)
	{
		return mLights.IsValidIndex(SlotIndex) ? mLights[SlotIndex].Event : FString();
	}
	return mDesigns.IsValidIndex(SlotIndex) ? mDesigns[SlotIndex].Event : FString();
}

bool UAMSignTabs::HasSlot(const FString& Event) const
{
	if (bBeltMode)
	{
		return mBelts.ContainsByPredicate([&Event](const FAMBeltSetting& S) { return S.Event == Event; });
	}
	return bLightMode
		? mLights.ContainsByPredicate([&Event](const FAMLightSetting& S) { return S.Event == Event; })
		: mDesigns.ContainsByPredicate([&Event](const FAMSignDesign& D) { return D.Event == Event; });
}

FAMBeltSetting& UAMSignTabs::GetBeltSlot(int32 Index)
{
	return mBelts.IsValidIndex(Index - 1) ? mBelts[Index - 1] : mBeltNormal;
}

bool UAMSignTabs::ReadBeltEditor(FAMBeltSetting& OutSetting, const FString& Event) const
{
	// What the machine has now (the game's window sets it on every change).
	const AFGBuildable* Machine = mSetupTarget.Get() ? mSetupTarget.Get() : GetTarget();
	if (!Machine)
	{
		return false;
	}
	OutSetting = AMBelt::Read(Machine, Event);
	// The game's window holds the settings in its own widgets (and does not always put them on the
	// machine at once): what they show is what we keep.
	const UUserWidget* Host = GetHostWindow();
	if (AMBelt::IsMerger(Machine))
	{
		for (const TCHAR* WidgetName : AMST_MergerRuleWidgets)
		{
			const UObject* Rule = AMST_GetObject(Host, FName(WidgetName));
			const FIntProperty* IndexProperty = Rule ? FindFProperty<FIntProperty>(Rule->GetClass(), TEXT("mIndex")) : nullptr;
			const FIntProperty* PriorityProperty = Rule ? FindFProperty<FIntProperty>(Rule->GetClass(), TEXT("mPriority")) : nullptr;
			if (IndexProperty && PriorityProperty)
			{
				const int32 Input = IndexProperty->GetPropertyValue_InContainer(Rule);
				if (OutSetting.Priorities.IsValidIndex(Input))
				{
					OutSetting.Priorities[Input] = PriorityProperty->GetPropertyValue_InContainer(Rule);
				}
			}
		}
	}
	else if (Host)
	{
		TArray<FSplitterSortRule> Rules;
		if (AMST_CallRules(const_cast<UUserWidget*>(Host), TEXT("GenerateRulesArray"), nullptr, &Rules))
		{
			OutSetting.RuleItems.Reset();
			OutSetting.RuleOutputs.Reset();
			for (const FSplitterSortRule& Rule : Rules)
			{
				OutSetting.RuleItems.Add(Rule.ItemClass);
				OutSetting.RuleOutputs.Add(Rule.OutputIndex);
			}
		}
	}
	UE_LOG(LogAutomatedMachines, Log, TEXT("Belt settings: read %s from the machine: %d rules, %d priorities"),
		Event.IsEmpty() ? TEXT("Default") : *Event, OutSetting.RuleItems.Num(), OutSetting.Priorities.Num());
	return true;
}

void UAMSignTabs::LoadBeltEditor(const FAMBeltSetting& Setting)
{
	AFGBuildable* Machine = mSetupTarget.Get();
	if (!Machine)
	{
		return;
	}
	// Into the game's window (its own widgets show them), and on the machine (the server).
	if (UUserWidget* Host = GetHostWindow())
	{
		if (AMBelt::IsMerger(Machine))
		{
			for (const TCHAR* WidgetName : AMST_MergerRuleWidgets)
			{
				UObject* Rule = AMST_GetObject(Host, FName(WidgetName));
				const FIntProperty* IndexProperty = Rule ? FindFProperty<FIntProperty>(Rule->GetClass(), TEXT("mIndex")) : nullptr;
				if (IndexProperty && Setting.Priorities.IsValidIndex(IndexProperty->GetPropertyValue_InContainer(Rule)))
				{
					AMST_SetMergerPriority(Rule, Setting.Priorities[IndexProperty->GetPropertyValue_InContainer(Rule)]);
				}
			}
		}
		else
		{
			TArray<FSplitterSortRule> Rules;
			const int32 Count = FMath::Min(Setting.RuleItems.Num(), Setting.RuleOutputs.Num());
			for (int32 Index = 0; Index < Count; ++Index)
			{
				Rules.Emplace(Setting.RuleItems[Index], Setting.RuleOutputs[Index]);
			}
			AMST_ClearSplitterLists(Host);
			if (!AMST_CallRules(Host, TEXT("PopulateRules"), &Rules, nullptr))
			{
				UE_LOG(LogAutomatedMachines, Warning, TEXT("Belt settings: the window has no Populate Rules"));
			}
			TArray<FSplitterSortRule> Shown;
			AMST_CallRules(Host, TEXT("GenerateRulesArray"), nullptr, &Shown);
			UE_LOG(LogAutomatedMachines, Log, TEXT("Belt settings: the window now shows %d rules (row has %d)"), Shown.Num(), Rules.Num());
		}
	}
	UAMRemoteCallObject::RequestPreviewBelt(GetOwningPlayer(), Machine, Setting);
	FString Described;
	for (int32 Index = 0; Index < Setting.Priorities.Num(); ++Index)
	{
		Described += FString::Printf(TEXT(" in%d=%d"), Index, Setting.Priorities[Index]);
	}
	for (int32 Index = 0; Index < Setting.RuleItems.Num(); ++Index)
	{
		Described += FString::Printf(TEXT(" [%s -> out%d]"), Setting.RuleItems[Index] ? *Setting.RuleItems[Index]->GetName() : TEXT("none"),
			Setting.RuleOutputs.IsValidIndex(Index) ? Setting.RuleOutputs[Index] : -1);
	}
	UE_LOG(LogAutomatedMachines, Log, TEXT("Belt settings: loaded %s:%s"), Setting.Event.IsEmpty() ? TEXT("Default") : *Setting.Event, *Described);
}

FAMLightSetting& UAMSignTabs::GetLightSlot(int32 Index)
{
	return mLights.IsValidIndex(Index - 1) ? mLights[Index - 1] : mLightNormal;
}

bool UAMSignTabs::ReadLightEditor(FAMLightSetting& OutSetting, const FString& Event) const
{
	// The window's own copy (what its controls show, also before the light has it back from the
	// server); the light's when the window has none.
	const UUserWidget* Host = GetHostWindow();
	const FStructProperty* DataProperty = Host ? FindFProperty<FStructProperty>(Host->GetClass(), TEXT("mControlData")) : nullptr;
	const AFGBuildable* Light = mSetupTarget.Get() ? mSetupTarget.Get() : GetTarget();
	if (!Light)
	{
		return false;
	}
	OutSetting = AMLight::Read(Light, Event);
	if (DataProperty && DataProperty->Struct == FLightSourceControlData::StaticStruct())
	{
		const FLightSourceControlData& Data = *DataProperty->ContainerPtrToValuePtr<FLightSourceControlData>(Host);
		OutSetting.ColorSlot = Data.ColorSlotIndex;
		OutSetting.Intensity = Data.Intensity;
		OutSetting.bNightMode = Data.IsTimeOfDayAware;
	}
	// On / standby: the window's standby button.
	const UObject* Standby = AMST_GetObject(Host, TEXT("mStandbyButton"));
	if (const FBoolProperty* Paused = Standby ? FindFProperty<FBoolProperty>(Standby->GetClass(), TEXT("mIsProductionPaused")) : nullptr)
	{
		OutSetting.bEnabled = !Paused->GetPropertyValue_InContainer(Standby);
	}
	return true;
}

void UAMSignTabs::LoadLightEditor(const FAMLightSetting& Setting)
{
	UUserWidget* Host = GetHostWindow();
	AFGBuildable* Light = mSetupTarget.Get();
	if (!Host || !Light)
	{
		return;
	}
	FLightSourceControlData Data;
	Data.ColorSlotIndex = Setting.ColorSlot;
	Data.Intensity = Setting.Intensity;
	Data.IsTimeOfDayAware = Setting.bNightMode;
	// The window's own values, then its own functions: they set the light and redraw the controls.
	if (const FStructProperty* DataProperty = FindFProperty<FStructProperty>(Host->GetClass(), TEXT("mControlData")))
	{
		if (DataProperty->Struct == FLightSourceControlData::StaticStruct())
		{
			*DataProperty->ContainerPtrToValuePtr<FLightSourceControlData>(Host) = Data;
		}
	}
	if (const FIntProperty* SlotProperty = FindFProperty<FIntProperty>(Host->GetClass(), TEXT("mCurrentColorSlot")))
	{
		SlotProperty->SetPropertyValue_InContainer(Host, Data.ColorSlotIndex);
	}
	if (const FDoubleProperty* IntensityProperty = FindFProperty<FDoubleProperty>(Host->GetClass(), TEXT("mNormalizedIntensity")))
	{
		IntensityProperty->SetPropertyValue_InContainer(Host, Data.Intensity);
	}
	AMST_Call(Host, TEXT("SetControlData"), [&Data](UFunction* Function, uint8* Params)
	{
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (const FStructProperty* Param = CastField<FStructProperty>(*It))
			{
				if (Param->Struct == FLightSourceControlData::StaticStruct())
				{
					*Param->ContainerPtrToValuePtr<FLightSourceControlData>(Params) = Data;
					break;
				}
			}
		}
	});
	AMST_CallWith<FBoolProperty>(Host, TEXT("Set Light Enabled"), Setting.bEnabled);
	if (UObject* Standby = AMST_GetObject(Host, TEXT("mStandbyButton")))
	{
		// (paused, update on server = false: the light is set by us and by the window.)
		AMST_CallWith<FBoolProperty>(Standby, TEXT("SetIsProductionPaused"), !Setting.bEnabled);
	}
	AMST_CallNoParams(Host, TEXT("UpdateColorSelector"));
	AMST_CallNoParams(Host, TEXT("UpdateIntensitySelector"));
	AMST_CallNoParams(Host, TEXT("UpdateNightModeSelector"));
	AMST_CallNoParams(Host, TEXT("UpdatePreviewMaterial"));
	// And on the light itself (the server), whatever the window did.
	UAMRemoteCallObject::RequestPreviewLight(GetOwningPlayer(), Light, Setting);
	UE_LOG(LogAutomatedMachines, Log, TEXT("Light settings: loaded %s (colour %d, intensity %.2f, night %d, on %d)"),
		Setting.Event.IsEmpty() ? TEXT("Default") : *Setting.Event, Setting.ColorSlot, Setting.Intensity, Setting.bNightMode ? 1 : 0, Setting.bEnabled ? 1 : 0);
}

bool UAMSignTabs::ReadEditor(FAMSignDesign& OutDesign, const FString& Event) const
{
	const UUserWidget* Host = GetHostWindow();
	const FStructProperty* DataProperty = Host ? FindFProperty<FStructProperty>(Host->GetClass(), AMST_SignDataProperty) : nullptr;
	if (!DataProperty || DataProperty->Struct != FPrefabSignData::StaticStruct())
	{
		return false;
	}
	OutDesign = AMSign::FromSignData(*DataProperty->ContainerPtrToValuePtr<FPrefabSignData>(Host), Event);
	return true;
}

void UAMSignTabs::LoadEditor(const FAMSignDesign& Design)
{
	UUserWidget* Host = GetHostWindow();
	const FStructProperty* DataProperty = Host ? FindFProperty<FStructProperty>(Host->GetClass(), AMST_SignDataProperty) : nullptr;
	if (!DataProperty || DataProperty->Struct != FPrefabSignData::StaticStruct())
	{
		return;
	}
	// Start from what the window has (keeps fields our design does not hold).
	FPrefabSignData Data = *DataProperty->ContainerPtrToValuePtr<FPrefabSignData>(Host);
	AMSign::ToSignData(Design, Data);
	AMST_Call(Host, AMST_SetSignDataFunction, [&Data](UFunction* Function, uint8* Params)
	{
		for (TFieldIterator<FProperty> It(Function); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (const FStructProperty* Param = CastField<FStructProperty>(*It))
			{
				if (Param->Struct == FPrefabSignData::StaticStruct())
				{
					Param->CopyCompleteValue(Param->ContainerPtrToValuePtr<void>(Params), &Data);
					break;
				}
			}
		}
	});
}

FAMSignDesign& UAMSignTabs::GetSlot(int32 Index)
{
	return mDesigns.IsValidIndex(Index - 1) ? mDesigns[Index - 1] : mNormal;
}

void UAMSignTabs::CaptureEditor()
{
	if (bBeltMode)
	{
		FAMBeltSetting& CurrentBelt = GetBeltSlot(mSelected);
		FAMBeltSetting EditedBelt;
		if (ReadBeltEditor(EditedBelt, CurrentBelt.Event))
		{
			CurrentBelt = EditedBelt;
		}
		return;
	}
	if (bLightMode)
	{
		FAMLightSetting& CurrentLight = GetLightSlot(mSelected);
		FAMLightSetting EditedLight;
		if (ReadLightEditor(EditedLight, CurrentLight.Event))
		{
			CurrentLight = EditedLight;
		}
		return;
	}
	FAMSignDesign& Current = GetSlot(mSelected);
	FAMSignDesign Edited;
	if (ReadEditor(Edited, Current.Event))
	{
		Current = Edited;
	}
}

void UAMSignTabs::SendDesigns()
{
	if (bBeltMode)
	{
		if (AFGBuildable* Machine = mSetupTarget.Get())
		{
			UAMRemoteCallObject::RequestSetBeltSettings(GetOwningPlayer(), Machine, mBeltNormal, mBelts);
			bHadDesigns = mBelts.Num() > 0;
		}
		return;
	}
	if (bLightMode)
	{
		if (AFGBuildable* Light = mSetupTarget.Get())
		{
			UAMRemoteCallObject::RequestSetLightSettings(GetOwningPlayer(), Light, mLightNormal, mLights);
			bHadDesigns = mLights.Num() > 0;
		}
		return;
	}
	if (AFGBuildableWidgetSign* Sign = Cast<AFGBuildableWidgetSign>(mSetupTarget.Get()))
	{
		UAMRemoteCallObject::RequestSetSignDesigns(GetOwningPlayer(), Sign, mNormal, mDesigns);
		bHadDesigns = mDesigns.Num() > 0;
	}
}

FSlateFontInfo UAMSignTabs::GetFont() const
{
	UObject* TabsContainer = AMST_GetObject(GetWindowFrame(), AMST_TabsContainerProperty);
	const UPanelWidget* Buttons = Cast<UPanelWidget>(AMST_GetObject(TabsContainer, AMST_ButtonsPanelProperty));
	const UUserWidget* FirstButton = Buttons && Buttons->GetChildrenCount() > 0 ? Cast<UUserWidget>(Buttons->GetChildAt(0)) : nullptr;
	const UTextBlock* Title = FirstButton && FirstButton->WidgetTree ? Cast<UTextBlock>(FirstButton->WidgetTree->FindWidget(TEXT("mTitleObject"))) : nullptr;
	return Title ? Title->GetFont() : GetDefault<UTextBlock>()->GetFont();
}

void UAMSignTabs::Setup()
{
	UObject* Frame = GetWindowFrame();
	AFGBuildable* Target = GetTarget();
	FArrayProperty* TabsProperty = Frame ? FindFProperty<FArrayProperty>(Frame->GetClass(), AMST_TabsProperty) : nullptr;
	const bool bHasTabs = TabsProperty && FScriptArrayHelper(TabsProperty, TabsProperty->ContainerPtrToValuePtr<void>(Frame)).Num() > 0;
	if (!Target || !bHasTabs)
	{
		// The window fills its tab list in its own construct: again next tick.
		if (++mSetupTries < 20)
		{
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UAMSignTabs::Setup));
			}
		}
		else
		{
			UE_LOG(LogAutomatedMachines, Warning, TEXT("Sign designs: no sign / light or no tab list in the window"));
		}
		return;
	}
	bLightMode = AMLight::IsLight(Target);
	bBeltMode = AMBelt::IsBelt(Target);
	mSetupTarget = Target;
	const AAMAutomationSubsystem* LightSubsystem = AAMAutomationSubsystem::Get(this);
	const FAMMachineRules* LightRules = LightSubsystem ? LightSubsystem->FindRules(Target) : nullptr;
	if (bBeltMode)
	{
		// The settings: ours if the machine has any, else what it has now is the normal one.
		mBelts.Reset();
		mSelected = 0;
		if (LightRules && LightRules->BeltSettings.Num() > 0)
		{
			mBeltNormal = LightRules->BeltNormal;
			mBelts = LightRules->BeltSettings;
			const int32 Showing = mBelts.IndexOfByPredicate([LightRules](const FAMBeltSetting& S) { return S.Event == LightRules->BeltShowing; });
			mSelected = Showing == INDEX_NONE ? 0 : Showing + 1;
			bHadDesigns = true;
		}
		else
		{
			ReadBeltEditor(mBeltNormal, FString());
			bHadDesigns = false;
		}
		bSetUp = true;
		AMST_Open = this;
		RebuildTabs();
		UE_LOG(LogAutomatedMachines, Log, TEXT("Belt settings for %s: %d event settings, tab %d selected"), *Target->GetName(), mBelts.Num(), mSelected);
		return;
	}
	if (bLightMode)
	{
		// The settings: ours if the light has any, else what it has now is the normal one.
		mLights.Reset();
		mSelected = 0;
		if (LightRules && LightRules->LightSettings.Num() > 0)
		{
			mLightNormal = LightRules->LightNormal;
			mLights = LightRules->LightSettings;
			const int32 Showing = mLights.IndexOfByPredicate([LightRules](const FAMLightSetting& S) { return S.Event == LightRules->LightShowing; });
			mSelected = Showing == INDEX_NONE ? 0 : Showing + 1;
			bHadDesigns = true;
		}
		else
		{
			ReadLightEditor(mLightNormal, FString());
			bHadDesigns = false;
		}
		bSetUp = true;
		AMST_Open = this;
		RebuildTabs();
		UE_LOG(LogAutomatedMachines, Log, TEXT("Light settings for %s: %d event settings, tab %d selected"), *Target->GetName(), mLights.Num(), mSelected);
		return;
	}
	AFGBuildableWidgetSign* Sign = Cast<AFGBuildableWidgetSign>(Target);

	// The designs: ours if the sign has any, else its current design is the normal one.
	mDesigns.Reset();
	mSelected = 0;
	const AAMAutomationSubsystem* Subsystem = AAMAutomationSubsystem::Get(this);
	const FAMMachineRules* Rules = Subsystem ? Subsystem->FindRules(Sign) : nullptr;
	if (Rules && Rules->SignDesigns.Num() > 0)
	{
		mNormal = Rules->SignNormal;
		mDesigns = Rules->SignDesigns;
		// The editor shows what the sign shows: select that tab.
		const int32 Showing = mDesigns.IndexOfByPredicate([Rules](const FAMSignDesign& D) { return D.Event == Rules->SignShowing; });
		mSelected = Showing == INDEX_NONE ? 0 : Showing + 1;
		bHadDesigns = true;
	}
	else
	{
		ReadEditor(mNormal, FString());
		bHadDesigns = false;
	}
	bSetUp = true;
	AMST_Open = this;
	RebuildTabs();
	UE_LOG(LogAutomatedMachines, Log, TEXT("Sign designs for %s: %d event designs, tab %d selected"), *Sign->GetName(), mDesigns.Num(), mSelected);
}

void UAMSignTabs::RebuildTabs()
{
	// Our list on the left of the designer, in the window's body row (the game's tab buttons are
	// made again and reused by the window, and a row in the title bar crowded it).
	UObject* Frame = GetWindowFrame();
	const UWidget* Body = Cast<UWidget>(AMST_GetObject(Frame, TEXT("WindowBody")));
	UHorizontalBox* BodyRow = Body ? Cast<UHorizontalBox>(Body->GetParent()) : nullptr;
	if (!BodyRow || !WidgetTree)
	{
		UE_LOG(LogAutomatedMachines, Warning, TEXT("Sign designs: no window body row to put the list in"));
		return;
	}
	constexpr float ListWidth = 250.f;
	constexpr float RowHeight = 36.f;
	if (!mSidePanel)
	{
		mSidePanel = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("AMSignDesignList"));
		mSidePanel->SetWidthOverride(ListWidth);
	}
	if (mSidePanel->GetParent() != BodyRow)
	{
		mSidePanel->RemoveFromParent();
		if (UHorizontalBoxSlot* ListSlot = Cast<UHorizontalBoxSlot>(BodyRow->InsertChildAt(0, mSidePanel)))
		{
			ListSlot->SetVerticalAlignment(VAlign_Fill);
			ListSlot->SetHorizontalAlignment(HAlign_Fill);
			ListSlot->SetSize(FSlateChildSize(ESlateSizeRule::Automatic));
		}
	}
	if (mTabScroll)
	{
		mTabScrollOffset = mTabScroll->GetScrollOffset();
	}
	mSidePanel->ClearChildren();
	mHandlers.Reset();

	const FSlateFontInfo Font = GetFont();
	UBorder* Panel = AMUI::MakeBox(WidgetTree, AMUI::SidePanel, FMargin(8.f));
	mSidePanel->AddChild(Panel);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Panel->AddChild(Column);
	if (UVerticalBoxSlot* TitleSlot = Column->AddChildToVerticalBox(AMUI::MakeText(WidgetTree, (bLightMode || bBeltMode) ? TEXT("Settings") : TEXT("Designs"), AMUI::SizedFont(Font, 15), AMUI::White)))
	{
		TitleSlot->SetPadding(FMargin(4.f, 2.f, 0.f, 8.f));
	}

	mTabScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	mTabScroll->SetScrollbarThickness(FVector2D(6.f, 6.f));
	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	mTabScroll->AddChild(Rows);
	if (UVerticalBoxSlot* ScrollSlot = Column->AddChildToVerticalBox(mTabScroll))
	{
		ScrollSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	UWidget* SelectedRow = nullptr;

	// One row: [icon] [name] [bin], the bin a button of its own next to the row's button.
	auto AddRow = [&](int32 Index, const FString& Title, bool bDesign)
	{
		UAMSignTabHandler* Handler = NewObject<UAMSignTabHandler>(this);
		Handler->Owner = this;
		Handler->Index = Index;
		mHandlers.Add(Handler);
		const bool bSelected = Index == mSelected;
		const FLinearColor Colour = bSelected ? AMUI::Orange : FLinearColor(FColor(87, 87, 87));

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		UTextBlock* Label = nullptr;
		UButton* RowButton = AMUI::MakeButton(WidgetTree, Title, Font, Colour, &Label);
		RowButton->OnClicked.AddDynamic(Handler, &UAMSignTabHandler::OnTabClicked);
		if (Label)
		{
			Label->SetColorAndOpacity(FSlateColor(AMUI::White));
		}
		if (bDesign && Label)
		{
			// The design's alarm with the Wi-Fi icon in front.
			UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			UImage* IconImage = AMUI::MakeImage(WidgetTree, AMST_TabIconPath, FVector2D(18.f, 18.f));
			if (UHorizontalBoxSlot* IconSlot = Content->AddChildToHorizontalBox(IconImage))
			{
				IconSlot->SetVerticalAlignment(VAlign_Center);
				IconSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			}
			Label->RemoveFromParent();
			if (UHorizontalBoxSlot* LabelSlot = Content->AddChildToHorizontalBox(Label))
			{
				LabelSlot->SetVerticalAlignment(VAlign_Center);
				LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			}
			if (UButtonSlot* ContentSlot = Cast<UButtonSlot>(RowButton->AddChild(Content)))
			{
				ContentSlot->SetHorizontalAlignment(HAlign_Fill);
				ContentSlot->SetVerticalAlignment(VAlign_Center);
			}
		}
		else if (UButtonSlot* LabelSlot = Label ? Cast<UButtonSlot>(Label->Slot) : nullptr)
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ButtonSize->SetHeightOverride(RowHeight);
		// A long name stops at the row's edge, before the bin (clipping the row, not the text:
		// the text's own box is shorter than its letters and cut them at the bottom).
		ButtonSize->SetClipping(EWidgetClipping::ClipToBounds);
		ButtonSize->AddChild(RowButton);
		if (UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(ButtonSize))
		{
			ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		if (bDesign)
		{
			UButton* Remove = AMUI::MakeRemoveButton(WidgetTree, Font);
			AMUI::SetButtonColor(Remove, Colour);
			Remove->OnClicked.AddDynamic(Handler, &UAMSignTabHandler::OnRemoveClicked);
			USizeBox* RemoveSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			RemoveSize->SetWidthOverride(RowHeight + 10.f);
			RemoveSize->SetHeightOverride(RowHeight);
			RemoveSize->AddChild(Remove);
			if (UHorizontalBoxSlot* RemoveSlot = Row->AddChildToHorizontalBox(RemoveSize))
			{
				RemoveSlot->SetPadding(FMargin(4.f, 0.f, 0.f, 0.f));
			}
		}
		if (UVerticalBoxSlot* RowSlot = Rows->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, Index == 0 ? 0.f : 4.f, 0.f, 0.f));
		}
		if (bSelected)
		{
			SelectedRow = Row;
		}
	};

	AddRow(0, TEXT("Default"), false);
	for (int32 Index = 0; Index < NumSlots(); ++Index)
	{
		AddRow(Index + 1, SlotEvent(Index), true);
	}

	// "+ Auto Settings" under the list (its handler's index is one past the designs: SelectTab opens the picker).
	UAMSignTabHandler* AddHandler = NewObject<UAMSignTabHandler>(this);
	AddHandler->Owner = this;
	AddHandler->Index = NumSlots() + 1;
	mHandlers.Add(AddHandler);
	mAddButton = AMUI::MakeButton(WidgetTree, AMST_AddTitle, Font, AMUI::Button, nullptr);
	mAddButton->OnClicked.AddDynamic(AddHandler, &UAMSignTabHandler::OnTabClicked);
	USizeBox* AddSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	AddSize->SetHeightOverride(RowHeight);
	AddSize->AddChild(mAddButton);
	if (UVerticalBoxSlot* AddSlot = Column->AddChildToVerticalBox(AddSize))
	{
		AddSlot->SetPadding(FMargin(0.f, 8.f, 0.f, 0.f));
	}

	UpdateListHeight();

	// Where it was before, and the selected row in view.
	mTabScroll->SetScrollOffset(mTabScrollOffset);
	if (SelectedRow && mSelected > 0)
	{
		mTabScroll->ScrollWidgetIntoView(SelectedRow, true, EDescendantScrollDestination::IntoView);
	}
}

void UAMSignTabs::SelectTab(int32 Index)
{
	UE_LOG(LogAutomatedMachines, Log, TEXT("Sign designs: tab %d clicked"), Index);
	if (Index == NumSlots() + 1)
	{
		// "+ Auto Settings" opens the picker under it; pressed again ("Cancel"), closes it.
		if (bPickerOpen)
		{
			ClosePicker();
		}
		else
		{
			OpenPicker();
		}
		return;
	}
	if (Index < 0 || Index > NumSlots())
	{
		return;
	}
	if (Index != mSelected)
	{
		CaptureEditor();
		mSelected = Index;
		if (bBeltMode)
		{
			LoadBeltEditor(GetBeltSlot(Index));
		}
		else if (bLightMode)
		{
			LoadLightEditor(GetLightSlot(Index));
		}
		else
		{
			LoadEditor(GetSlot(Index));
		}
		// The highlight (orange) moves: on the next tick, not inside the click.
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UAMSignTabs::RebuildTabs));
		}
	}
}

void UAMSignTabs::AddDesign(const FString& Alarm)
{
	ClosePicker();
	const FString Event = AMRules::NormalizeEventName(Alarm);
	if (Event.IsEmpty())
	{
		RebuildTabs();
		return;
	}
	CaptureEditor();
	int32 Existing = INDEX_NONE;
	for (int32 SlotIndex = 0; SlotIndex < NumSlots(); ++SlotIndex)
	{
		if (SlotEvent(SlotIndex) == Event)
		{
			Existing = SlotIndex;
		}
	}
	if (Existing != INDEX_NONE)
	{
		SelectTab(Existing + 1);
		RebuildTabs();
		return;
	}
	// Starts as a copy of the row being edited.
	if (bBeltMode)
	{
		FAMBeltSetting Setting = GetBeltSlot(mSelected);
		Setting.Event = Event;
		mBelts.Add(Setting);
	}
	else if (bLightMode)
	{
		FAMLightSetting Setting = GetLightSlot(mSelected);
		Setting.Event = Event;
		mLights.Add(Setting);
	}
	else
	{
		FAMSignDesign Design = GetSlot(mSelected);
		Design.Event = Event;
		mDesigns.Add(Design);
	}
	mSelected = NumSlots();
	RebuildTabs();
	SendDesigns();
	UE_LOG(LogAutomatedMachines, Log, TEXT("Sign designs: added %s"), *Event);
}

void UAMSignTabs::RemoveDesign(int32 Index)
{
	if (Index < 1 || Index > NumSlots())
	{
		return;
	}
	CaptureEditor();
	const bool bWasSelected = Index == mSelected;
	if (bBeltMode)
	{
		mBelts.RemoveAt(Index - 1);
	}
	else if (bLightMode)
	{
		mLights.RemoveAt(Index - 1);
	}
	else
	{
		mDesigns.RemoveAt(Index - 1);
	}
	if (bWasSelected)
	{
		mSelected = 0;
		if (bBeltMode)
		{
			LoadBeltEditor(mBeltNormal);
		}
		else if (bLightMode)
		{
			LoadLightEditor(mLightNormal);
		}
		else
		{
			LoadEditor(mNormal);
		}
	}
	else if (mSelected > Index)
	{
		--mSelected;
	}
	RebuildTabs();
	SendDesigns();
}

void UAMSignTabs::UpdateListHeight()
{
	const UWidget* Body = Cast<UWidget>(AMST_GetObject(GetWindowFrame(), TEXT("WindowBody")));
	if (!mSidePanel || !Body)
	{
		return;
	}
	// The designer page's own height (without us: we are its neighbour, not inside it).
	const float PageHeight = static_cast<float>(Body->GetDesiredSize().Y);
	if (PageHeight > 100.f)
	{
		if (!FMath::IsNearlyEqual(mSidePanel->GetHeightOverride(), PageHeight, 1.f))
		{
			mSidePanel->SetHeightOverride(PageHeight);
		}
	}
	else if (mSidePanel->GetMaxDesiredHeight() <= 0.f)
	{
		// Not measured yet: at most this high meanwhile.
		mSidePanel->SetMaxDesiredHeight(560.f);
	}
}

void UAMSignTabs::OpenPicker()
{
	ClosePicker();
	if (!mLayer)
	{
		return;
	}
	const FSlateFontInfo Font = GetFont();

	// Alarms without a design on this sign yet.
	mPickerAlarms.Reset();
	if (const AAMAutomationSubsystem* Subsystem = AAMAutomationSubsystem::Get(this))
	{
		for (const FString& Alarm : Subsystem->GetAllEventNames())
		{
			if (!Alarm.IsEmpty() && !HasSlot(Alarm))
			{
				mPickerAlarms.Add(Alarm);
			}
		}
	}

	// A see-through button over the page: a click outside the picker closes it.
	UButton* Background = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	FButtonStyle Clear;
	Clear.SetNormal(FSlateNoResource());
	Clear.SetHovered(FSlateNoResource());
	Clear.SetPressed(FSlateNoResource());
	Background->SetStyle(Clear);
	Background->OnClicked.AddDynamic(this, &UAMSignTabs::OnPickerBackgroundClicked);
	if (UCanvasPanelSlot* BackgroundSlot = mLayer->AddChildToCanvas(Background))
	{
		BackgroundSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		BackgroundSlot->SetOffsets(FMargin(0.f));
	}

	constexpr float Width = 300.f;
	USizeBox* WindowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	WindowSize->SetWidthOverride(Width);
	UBorder* Window = AMUI::MakeBox(WidgetTree, AMUI::SidePanel, FMargin(0.f, 0.f, 0.f, 4.f));
	WindowSize->AddChild(Window);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Window->AddChild(Column);

	USizeBox* SearchSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SearchSize->SetHeightOverride(36.f);
	UBorder* SearchField = AMUI::MakeBox(WidgetTree, AMUI::Field, FMargin(10.f, 0.f));
	SearchField->SetVerticalAlignment(VAlign_Center);
	AMUI::MarkAsInputBox(SearchField);
	SearchSize->AddChild(SearchField);
	mPickerSearch = WidgetTree->ConstructWidget<UEditableText>(UEditableText::StaticClass());
	mPickerSearch->SetFont(Font);
	mPickerSearch->SetHintText(FText::FromString((bLightMode || bBeltMode) ? TEXT("settings for which event?") : TEXT("design for which event?")));
	mPickerSearch->OnTextChanged.AddDynamic(this, &UAMSignTabs::OnPickerSearchChanged);
	mPickerSearch->OnTextCommitted.AddDynamic(this, &UAMSignTabs::OnPickerSearchCommitted);
	SearchField->AddChild(mPickerSearch);
	Column->AddChildToVerticalBox(SearchSize);

	USizeBox* ListSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ListSize->SetMaxDesiredHeight(300.f);
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	Scroll->SetScrollbarThickness(FVector2D(6.f, 6.f));
	ListSize->AddChild(Scroll);
	mPickerList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	Scroll->AddChild(mPickerList);
	if (UVerticalBoxSlot* ListSlot = Column->AddChildToVerticalBox(ListSize))
	{
		ListSlot->SetPadding(FMargin(4.f, 4.f, 4.f, 0.f));
	}
	FillPicker(FString());

	// Floating over the page, its bottom right just left of and level with "+ Auto Settings" (the list
	// is on the page's right), growing upwards. This widget is never collapsed, so its geometry is
	// known (from the frames already drawn).
	FVector2D Position(8.0, 300.0);
	const FGeometry& PageGeometry = GetCachedGeometry();
	const FVector2D PageSize = PageGeometry.GetLocalSize();
	if (mAddButton)
	{
		const FGeometry& AnchorGeometry = mAddButton->GetCachedGeometry();
		const FVector2D AnchorBottom = PageGeometry.AbsoluteToLocal(AnchorGeometry.GetAbsolutePosition() + FVector2D(0.0, AnchorGeometry.GetAbsoluteSize().Y));
		Position.Y = AnchorBottom.Y;
	}
	Position.X = FMath::Max(0.0, PageSize.X - Width - 8.0);
	Position.Y = FMath::Clamp(Position.Y, 0.0, FMath::Max(0.0, PageSize.Y));
	if (UCanvasPanelSlot* WindowSlot = mLayer->AddChildToCanvas(WindowSize))
	{
		WindowSlot->SetAnchors(FAnchors(0.f, 0.f));
		WindowSlot->SetAlignment(FVector2D(0.0, 1.0));
		WindowSlot->SetAutoSize(true);
		WindowSlot->SetPosition(Position);
	}
	bPickerOpen = true;

	if (UWorld* World = GetWorld())
	{
		TWeakObjectPtr<UEditableText> WeakSearch(mPickerSearch);
		World->GetTimerManager().SetTimerForNextTick([WeakSearch]()
		{
			if (UEditableText* Search = WeakSearch.Get())
			{
				Search->SetKeyboardFocus();
			}
		});
	}
}

void UAMSignTabs::FillPicker(const FString& Filter)
{
	if (!mPickerList)
	{
		return;
	}
	mPickerList->ClearChildren();
	mPickerHandlers.Reset();
	const FSlateFontInfo Font = GetFont();
	const FString Typed = AMRules::NormalizeEventName(Filter);
	int32 Shown = 0;
	for (const FString& Alarm : mPickerAlarms)
	{
		if (!Typed.IsEmpty() && !Alarm.Contains(Typed))
		{
			continue;
		}
		++Shown;
		UAMSignTabHandler* Handler = NewObject<UAMSignTabHandler>(this);
		Handler->Owner = this;
		Handler->Alarm = Alarm;
		mPickerHandlers.Add(Handler);
		UTextBlock* Label = nullptr;
		UButton* Option = AMUI::MakeButton(WidgetTree, Alarm, Font, AMUI::Option, &Label);
		if (UButtonSlot* LabelSlot = Label ? Cast<UButtonSlot>(Label->Slot) : nullptr)
		{
			LabelSlot->SetHorizontalAlignment(HAlign_Left);
		}
		Option->OnClicked.AddDynamic(Handler, &UAMSignTabHandler::OnAlarmChosen);
		if (UVerticalBoxSlot* OptionSlot = mPickerList->AddChildToVerticalBox(Option))
		{
			OptionSlot->SetPadding(FMargin(0.f, 1.f, 0.f, 0.f));
		}
	}
	if (Shown == 0)
	{
		UBorder* Message = AMUI::MakeBox(WidgetTree, AMUI::Option, FMargin(12.f, 7.f));
		Message->AddChild(AMUI::MakeText(WidgetTree, Typed.IsEmpty()
			? FString(TEXT("No events yet: type a name and press Enter."))
			: FString::Printf(TEXT("Enter: new %s for %s"), (bLightMode || bBeltMode) ? TEXT("settings") : TEXT("design"), *Typed), Font, AMUI::Grey));
		mPickerList->AddChildToVerticalBox(Message);
	}
}

void UAMSignTabs::OnPickerSearchChanged(const FText& Text)
{
	FillPicker(Text.ToString());
}

void UAMSignTabs::OnPickerSearchCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnCleared)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimerForNextTick([WeakThis = TWeakObjectPtr<UAMSignTabs>(this)]()
			{
				if (UAMSignTabs* Tabs = WeakThis.Get())
				{
					Tabs->ClosePicker();
				}
			});
		}
		return;
	}
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}
	// The first alarm shown, or a new one with the typed name (next tick: not inside the commit).
	const FString Typed = AMRules::NormalizeEventName(Text.ToString());
	FString Chosen = Typed;
	for (const FString& Alarm : mPickerAlarms)
	{
		if (Typed.IsEmpty() || Alarm.Contains(Typed))
		{
			Chosen = Alarm;
			break;
		}
	}
	if (Chosen.IsEmpty())
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		TWeakObjectPtr<UAMSignTabs> WeakThis(this);
		World->GetTimerManager().SetTimerForNextTick([WeakThis, Chosen]()
		{
			if (UAMSignTabs* Tabs = WeakThis.Get())
			{
				Tabs->AddDesign(Chosen);
			}
		});
	}
}

void UAMSignTabs::OnPickerBackgroundClicked()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UAMSignTabs::ClosePicker));
	}
}

void UAMSignTabs::ClosePicker()
{
	if (mLayer)
	{
		mLayer->ClearChildren();
	}
	bPickerOpen = false;
	mPickerList = nullptr;
	mPickerSearch = nullptr;
	mPickerHandlers.Reset();
}
