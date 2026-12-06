#include "UI/AMWidgetHooks.h"
#include "AutomatedMachinesModule.h"
#include "UI/AMAutomationTab.h"
#include "UI/AMSignTabs.h"
#include "Patching/WidgetBlueprintHookManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "UObject/Package.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"

namespace
{
	/** The window of the Smelter, Constructor, Assembler, ... (one class for all manufacturers). */
	const TCHAR* const AMWH_ManufacturingWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Manufacturing.Widget_Manufacturing_C");

	/** Its tab pages, side by side: "Select Recipe", "Production", and then ours. */
	const TCHAR* const AMWH_ManufacturingPages = TEXT("HorizontalBox_1");

	/** The HUB terminal and its tab pages ("Select Milestone", "Active Milestone", and then ours). */
	const TCHAR* const AMWH_HubWindow = TEXT("/Game/FactoryGame/Buildable/Factory/TradingPost/UI/BPW_Hub.BPW_Hub_C");
	const TCHAR* const AMWH_HubPages = TEXT("HorizontalBox_25");

	// MAM: the same sliding pages (dump 5 Nov 2026: pages MolecularAnalysisMachine and HardDriveLibrary
	// in HorizontalBox_0). The window's path is looked up by its name, BPW_MAM.
	const TCHAR* const AMWH_MamWindowName = TEXT("BPW_MAM");
	const TCHAR* const AMWH_MamPages = TEXT("HorizontalBox_0");

	/** The class path of a game widget blueprint, by its asset name (e.g. ".../BPW_MAM.BPW_MAM_C"). */
	FString AMWH_FindWidgetPath(const TCHAR* AssetName)
	{
		IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
		for (const TCHAR* Folder : { TEXT("/Game/FactoryGame/Buildable/Factory/Mam"), TEXT("/Game/FactoryGame/Interface"), TEXT("/Game/FactoryGame") })
		{
			TArray<FAssetData> Assets;
			Registry.GetAssetsByPath(FName(Folder), Assets, true);
			for (const FAssetData& Asset : Assets)
			{
				if (Asset.AssetName == FName(AssetName))
				{
					return FString::Printf(TEXT("%s.%s_C"), *Asset.PackageName.ToString(), AssetName);
				}
			}
		}
		return FString();
	}

	// Miners (Mk1-3): a window with one page (no tab pages). Our widget goes into that page first,
	// then moves itself next to it (UAMAutomationTab::SetupSinglePage).
	const TCHAR* const AMWH_ExtractorWindow = TEXT("/Game/FactoryGame/Interface/UI/InGame/Widget_ResourceExtractorUI.Widget_ResourceExtractorUI_C");
	const TCHAR* const AMWH_ExtractorPage = TEXT("CanvasPanel_3");

	// Storage containers (Mk1, Mk2): also a one-page window. mInventoryVertBox is a variable of the
	// window, inside its page (from the window's asset; to confirm with the dump).
	const TCHAR* const AMWH_StorageWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Storage.Widget_Storage_C");
	const TCHAR* const AMWH_StoragePage = TEXT("mInventoryVertBox");

	// Fuel generators (Biomass Burner, ...): a one-page window too. Its page panel has no stable
	// name, so the hook goes into the panel holding the standby button (Indirect_Child: the
	// named widget's parent), a variable every machine window with a standby switch has.
	const TCHAR* const AMWH_GeneratorWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Generator.Widget_Generator_C");
	const TCHAR* const AMWH_StandbyButton = TEXT("Widget_StandbyButton");

	// Water Extractor (BPW_ExtractorPump, dump 6 Nov 2026; maybe also the Oil Extractor): a one-page
	// window like the generators', hooked the same way (next to its standby button).
	const TCHAR* const AMWH_PumpWindow = TEXT("/Game/FactoryGame/Buildable/Factory/WaterPump/UI/BPW_ExtractorPump.BPW_ExtractorPump_C");

	// Valves: a one-page window without a standby button (dump 6 Nov 2026). Hooked into its page canvas
	// through its slider. (Pipeline pumps are not automated: little to do, and a small window.)
	const TCHAR* const AMWH_ValveWindow = TEXT("/Game/FactoryGame/Buildable/Factory/PipeValve/UI/BPW_PipeValve.BPW_PipeValve_C");
	const TCHAR* const AMWH_ValvePageChild = TEXT("mSlider");

	// Fluid buffers (also the industrial one): Widget_PipeStorageTank (dump 6 Nov 2026), one page: an
	// overlay holding the background and BPW_PipeModule (tank, flush handle). Hooked into that overlay.
	const TCHAR* const AMWH_BufferWindow = TEXT("/Game/FactoryGame/Buildable/Factory/StorageTank/Widget_PipeStorageTank.Widget_PipeStorageTank_C");
	const TCHAR* const AMWH_BufferPageChild = TEXT("BPW_PipeModule");

	// AWESOME Sink: BPW_ResourceSink (dump 6 Nov 2026), one page (CanvasPanel_0 in SizeBox_0) holding the
	// standby button: hooked like the generators.
	const TCHAR* const AMWH_SinkWindow = TEXT("/Game/FactoryGame/Buildable/Factory/ResourceSink/UI/BPW_ResourceSink.BPW_ResourceSink_C");

	// Railway signals (block and path): Widget_RailroadSignal (dump 7 Nov 2026), one small page
	// (CanvasPanel_1 in SizeBox_0: the signal picture and its state). Hooked through its picture.
	const TCHAR* const AMWH_SignalWindow = TEXT("/Game/FactoryGame/Buildable/Factory/Train/Signal/Widget_RailroadSignal.Widget_RailroadSignal_C");
	const TCHAR* const AMWH_SignalPageChild = TEXT("mBackdrop");

	// Train stations: Widget_TrainStationNew (dump 7 Nov 2026), sliding pages in HorizontalBox_0 like the
	// production window.
	const TCHAR* const AMWH_StationWindow = TEXT("/Game/FactoryGame/Buildable/Factory/Train/Station/Widget_TrainStationNew.Widget_TrainStationNew_C");

	// Freight platforms (dump 7 Nov 2026), one page each: items Widget_Train_DockingStation (CanvasPanel_149,
	// hooked through its background image "bg"), fluids BPW_Train_DockingStation_Fluid (CanvasPanel_0,
	// through BPW_PipeModule like the fluid buffer).
	const TCHAR* const AMWH_PlatformWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Train_DockingStation.Widget_Train_DockingStation_C");
	const TCHAR* const AMWH_FluidPlatformWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/BPW_Train_DockingStation_Fluid.BPW_Train_DockingStation_Fluid_C");
	// Truck stations (7 Nov 2026): one canvas page (CanvasPanel_68), hooked through its background mStationBG.
	// Power Storage (14 Nov 2026): one page (CanvasPanel_103), hooked through its background mWindowBG.
	const TCHAR* const AMWH_PowerStorageWindow = TEXT("/Game/FactoryGame/Buildable/Factory/PowerStorage/UI/BPW_PowerStorage.BPW_PowerStorage_C");
	// Alien Power Augmenter (17 Nov 2026): one page (CanvasPanel_0 in WindowBody), hooked through its console image mConsole.
	const TCHAR* const AMWH_AugmenterWindow = TEXT("/Game/FactoryGame/Buildable/Factory/AlienPower/UI/BPW_AlienPower.BPW_AlienPower_C");
	// Dimensional Depot uploader (17 Nov 2026): one page (CanvasPanel_56 inside mDropArea), hooked through its background mBackdrop.
	const TCHAR* const AMWH_DepotUplinkWindow = TEXT("/Game/FactoryGame/Buildable/Factory/CentralStorage/BPW_CentralStorage.BPW_CentralStorage_C");
	// Resource Well Pressurizer and its extractors (17 Nov 2026): one page each (CanvasPanel_101 / CanvasPanel_43), hooked through their background "bg".
	const TCHAR* const AMWH_PressurizerWindow = TEXT("/Game/FactoryGame/Buildable/Factory/FrackingSmasher/UI/BPW_FrackingSmasher.BPW_FrackingSmasher_C");
	const TCHAR* const AMWH_WellExtractorWindow = TEXT("/Game/FactoryGame/Buildable/Factory/FrackingSmasher/UI/BPW_FrackingExtractor.BPW_FrackingExtractor_C");
	// Drone Port (14 Nov 2026): sliding pages (Drone Port / This Port / All Ports) inside HorizontalBox_66.
	const TCHAR* const AMWH_DronePortWindow = TEXT("/Game/FactoryGame/Buildable/Factory/DroneStation/UI/BPW_Drone_Port.BPW_Drone_Port_C");
	const TCHAR* const AMWH_TruckStationWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_DockingStation.Widget_DockingStation_C");

	// Signs: the Sign Designer gets design tabs (UAMSignTabs), not an Automation page. Hooked into
	// the page panel holding its Revert Settings button (mSaveButton).
	const TCHAR* const AMWH_SignWindow = TEXT("/Game/FactoryGame/Interface/UI/InGame/Signs/BPW_SignInteractWidget.BPW_SignInteractWidget_C");
	const TCHAR* const AMWH_SignPageChild = TEXT("mSaveButton");

	// Lights and light control panels: one window (dump 6 Nov 2026), a canvas page; the same side
	// list as the signs (UAMSignTabs in light mode), hooked next to its Copy / Paste buttons.
	const TCHAR* const AMWH_LightWindow = TEXT("/Game/FactoryGame/Buildable/Factory/LightsControlPanel/UI/BPW_LightsControlPanel.BPW_LightsControlPanel_C");
	const TCHAR* const AMWH_LightPageChild = TEXT("mCopyPasteButtons");

	// Smart splitter, programmable splitter, priority merger (dumps 14 Nov 2026): three single-page windows,
	// each with a Copy / Paste buttons panel (mCopyPasteButtons); the same side list as the lights.
	const TCHAR* const AMWH_SmartSplitterWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_SplitterSmart.Widget_SplitterSmart_C");
	const TCHAR* const AMWH_ProgrammableSplitterWindow = TEXT("/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_SplitterProgrammable.Widget_SplitterProgrammable_C");
	const TCHAR* const AMWH_PriorityMergerWindow = TEXT("/Game/FactoryGame/Buildable/Factory/CA_MergerPriority/UI/Widget_MergerPriority.Widget_MergerPriority_C");

	// Power switches and priority power switches: one window with sliding pages, like the production
	// window (dump 5 Nov 2026): the switch page and the priority list (its tab button is collapsed on
	// a plain power switch) side by side in HorizontalBox_0.
	const TCHAR* const AMWH_PowerSwitchWindow = TEXT("/Game/FactoryGame/Buildable/Factory/PowerSwitch/UI/BPW_PowerSwitch.BPW_PowerSwitch_C");
	const TCHAR* const AMWH_PowerSwitchPages = TEXT("HorizontalBox_0");

	// The player's inventory (Tab key, dump 6 Dec 2026; issue #6): an Events Overview tab in its inventory window.
	// Widget_PlayerInventory_C: HorizontalBox_0 holds the depot window, the inventory window (mInventoryWindow,
	// a dark frame with one tab), mSideMenuVerticalSlot and the equipment window. Hooked into that box (through
	// mSideMenuVerticalSlot), then the page moves itself into the inventory frame's row (single-page setup).
	const TCHAR* const AMWH_PlayerMenuWindow = TEXT("/Game/FactoryGame/Character/Player/Widget_PlayerInventory.Widget_PlayerInventory_C");
	const TCHAR* const AMWH_PlayerMenuPageChild = TEXT("mSideMenuVerticalSlot");

	bool AMWH_Registered = false;

	/** Adds UAMAutomationTab as the last page of a window's tab pages. */
	void AMWH_HookPages(UWidgetBlueprintHookManager* HookManager, const TCHAR* Window, const TCHAR* Pages, const TCHAR* HookName, bool bSlotSetup = true,
		EWidgetBlueprintHookParentType ParentType = EWidgetBlueprintHookParentType::Direct_Any, UClass* WidgetClass = nullptr,
		const TCHAR* WidgetName = TEXT("AM_AutomationTab"))
	{
		UWidgetBlueprintHookData* Hook = NewObject<UWidgetBlueprintHookData>(GetTransientPackage(), HookName);
		Hook->AddToRoot();
		Hook->DeveloperComment = TEXT("Automated Machines: Automation tab page");
		Hook->WidgetClass = TSoftClassPtr<UUserWidget>(FSoftObjectPath(Window));
		Hook->NewWidgetClass = WidgetClass ? WidgetClass : UAMAutomationTab::StaticClass();
		Hook->NewWidgetName = WidgetName;
		Hook->ParentWidgetType = ParentType;
		Hook->ParentWidgetName = Pages;

		// SML 3.12 bug: the generic slot setup crashes on a VerticalBox parent (its VerticalBox branch
		// calls SetSize on a null HorizontalBoxSlot). One-page windows move our widget anyway, so
		// their hooks go without a slot setup.
		if (bSlotSetup)
		{
			UWidgetBlueprintHookSlot_Generic* SlotSetup = NewObject<UWidgetBlueprintHookSlot_Generic>(Hook);
			SlotSetup->Size = FSlateChildSize(ESlateSizeRule::Automatic);
			SlotSetup->HorizontalAlignment = HAlign_Fill;
			SlotSetup->VerticalAlignment = VAlign_Fill;
			Hook->SlotConfiguration = SlotSetup;
		}

		HookManager->RegisterWidgetBlueprintHook(Hook);
		UE_LOG(LogAutomatedMachines, Log, TEXT("Registered the Automation tab hook on %s"), Window);
	}

	void AMWH_Register()
	{
		if (AMWH_Registered || !GEngine)
		{
			return;
		}
		UWidgetBlueprintHookManager* HookManager = GEngine->GetEngineSubsystem<UWidgetBlueprintHookManager>();
		if (!HookManager)
		{
			return;
		}
		AMWH_Registered = true;
		AMWH_HookPages(HookManager, AMWH_ManufacturingWindow, AMWH_ManufacturingPages, TEXT("AM_ManufacturingAutomationTabHook"));
		AMWH_HookPages(HookManager, AMWH_HubWindow, AMWH_HubPages, TEXT("AM_HubAutomationTabHook"));
		// A second page in the HUB: every alarm of the world (UAMAutomationTab in overview mode, by its name).
		AMWH_HookPages(HookManager, AMWH_HubWindow, AMWH_HubPages, TEXT("AM_HubOverviewTabHook"), true,
			EWidgetBlueprintHookParentType::Direct_Any, nullptr, TEXT("AM_OverviewTab"));
		// The player's inventory: the Events Overview only (no slot setup: it moves itself into the inventory frame).
		AMWH_HookPages(HookManager, AMWH_PlayerMenuWindow, AMWH_PlayerMenuPageChild, TEXT("AM_PlayerMenuOverviewTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, nullptr, TEXT("AM_OverviewTab"));
		const FString MamWindow = AMWH_FindWidgetPath(AMWH_MamWindowName);
		UE_LOG(LogAutomatedMachines, Log, TEXT("MAM window: %s"), MamWindow.IsEmpty() ? TEXT("not found") : *MamWindow);
		if (!MamWindow.IsEmpty())
		{
			AMWH_HookPages(HookManager, *MamWindow, AMWH_MamPages, TEXT("AM_MamAutomationTabHook"));
		}
		AMWH_HookPages(HookManager, AMWH_PowerSwitchWindow, AMWH_PowerSwitchPages, TEXT("AM_PowerSwitchAutomationTabHook"));
		AMWH_HookPages(HookManager, AMWH_ExtractorWindow, AMWH_ExtractorPage, TEXT("AM_ExtractorAutomationTabHook"));
		AMWH_HookPages(HookManager, AMWH_StorageWindow, AMWH_StoragePage, TEXT("AM_StorageAutomationTabHook"), false);
		AMWH_HookPages(HookManager, AMWH_GeneratorWindow, AMWH_StandbyButton, TEXT("AM_GeneratorAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_PumpWindow, AMWH_StandbyButton, TEXT("AM_PumpAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_ValveWindow, AMWH_ValvePageChild, TEXT("AM_ValveAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_BufferWindow, AMWH_BufferPageChild, TEXT("AM_BufferAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_SinkWindow, AMWH_StandbyButton, TEXT("AM_SinkAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_SignalWindow, AMWH_SignalPageChild, TEXT("AM_SignalAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_StationWindow, TEXT("HorizontalBox_0"), TEXT("AM_StationAutomationTabHook"));
		AMWH_HookPages(HookManager, AMWH_PlatformWindow, TEXT("bg"), TEXT("AM_PlatformAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_FluidPlatformWindow, TEXT("BPW_PipeModule"), TEXT("AM_FluidPlatformAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_PowerStorageWindow, TEXT("mWindowBG"), TEXT("AM_PowerStorageAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_AugmenterWindow, TEXT("mConsole"), TEXT("AM_AugmenterAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_DepotUplinkWindow, TEXT("mBackdrop"), TEXT("AM_DepotUplinkAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_PressurizerWindow, TEXT("bg"), TEXT("AM_PressurizerAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_WellExtractorWindow, TEXT("bg"), TEXT("AM_WellExtractorAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_DronePortWindow, TEXT("HorizontalBox_66"), TEXT("AM_DronePortAutomationTabHook"));
		AMWH_HookPages(HookManager, AMWH_TruckStationWindow, TEXT("mStationBG"), TEXT("AM_TruckStationAutomationTabHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child);
		AMWH_HookPages(HookManager, AMWH_SignWindow, AMWH_SignPageChild, TEXT("AM_SignDesignTabsHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, UAMSignTabs::StaticClass());
		AMWH_HookPages(HookManager, AMWH_LightWindow, AMWH_LightPageChild, TEXT("AM_LightSettingsTabsHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, UAMSignTabs::StaticClass());
		AMWH_HookPages(HookManager, AMWH_SmartSplitterWindow, AMWH_LightPageChild, TEXT("AM_SmartSplitterSettingsTabsHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, UAMSignTabs::StaticClass());
		AMWH_HookPages(HookManager, AMWH_ProgrammableSplitterWindow, AMWH_LightPageChild, TEXT("AM_ProgrammableSplitterSettingsTabsHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, UAMSignTabs::StaticClass());
		AMWH_HookPages(HookManager, AMWH_PriorityMergerWindow, AMWH_LightPageChild, TEXT("AM_PriorityMergerSettingsTabsHook"), false,
			EWidgetBlueprintHookParentType::Indirect_Child, UAMSignTabs::StaticClass());
	}
}

void AMWidgetHooks::Install()
{
	FWorldDelegates::OnPostWorldInitialization.AddLambda([](UWorld*, const UWorld::InitializationValues)
	{
		AMWH_Register();
	});
}
