# Adding to the game's own windows: a recipe (Satisfactory 1.x, SML 3.12)

How Automated Machines adds an "Automation" tab to the game's machine windows, written so the next
person (or AI) can do the same for another window in one or two builds instead of ten. Every step
below was tested in game on 4-5 Nov 2026 unless marked otherwise.

The official SML documentation covers **Widget Blueprint Hooks** (adding a widget of yours into a
widget of the game: <https://docs.ficsit.app/satisfactory-modding/latest/Development/ModLoader/WidgetBlueprintHooks.html>).
It says nothing about the game's tab system, window frames or inventory panel: everything about
those below was found by dumping the windows at run time.

## 1. Find the window of a building

1. The building's blueprint names its window. On the dev PC the starter project has placeholder
   copies of every asset under `D:\SFMods\SML\Content\FactoryGame\...`. Run `strings` on the
   building's `.uasset` and look next to `mInteractWidgetSoftClass`:
   - `Build_SmelterMk1` -> `/Game/FactoryGame/Buildable/-Shared/Widgets/Widget_Manufacturing.Widget_Manufacturing_C`
     (Smelter, Constructor, Assembler, Foundry, Manufacturer, Refinery, Blender, Packager,
     Particle Accelerator, Converter, Quantum Encoder)
   - `Build_MinerMk1` -> `/Game/FactoryGame/Interface/UI/InGame/Widget_ResourceExtractorUI.Widget_ResourceExtractorUI_C`
   - HUB terminal -> `/Game/FactoryGame/Buildable/Factory/TradingPost/UI/BPW_Hub.BPW_Hub_C`
2. `strings` on the window's own `.uasset` gives its widget and variable names (e.g. whether it has
   `Widget_SlidingTabs`), but not the tree. For the tree, use the dump.

## 2. Dump the window at run time

`Source/AutomatedMachines/Private/Debug/AMWidgetDump.cpp` (development only, remove before release):

- Put the window class in `AMWD_TreeClasses` (e.g. `Widget_ResourceExtractorUI_C`) and the classes
  whose variables and functions you want in `AMWD_ReflectionClasses` (the frame
  `Widget_Window_DarkMode_C`, `Widget_TabsContainer_C`, `Widget_SlidingTabs_C`,
  `Widget_SlidingTabs_Button_C`).
- Build, open the window in game for a few seconds, close the game.
- Read `C:\Users\magikgpdwin4\AppData\Local\FactoryGame\Saved\Logs\FactoryGame.log`, lines
  `[WidgetDump]`: every widget with its class, slot type and visibility; then variables (with values)
  and functions of the reflection classes.

## 3. What every game window has: the dark frame

All the windows above use the same frame, `Widget_Window_DarkMode_C`. The window's variable for it is
usually `Widget_Window_DarkMode`, but the storage window calls it `WidgetWindowDarkMode`: find it by
class (first object variable holding a `Widget_Window_DarkMode_C`), not by name. Useful parts, all reached by reflection (they are Blueprint):

| Name | What |
|---|---|
| `mTabs` (array of struct: a Text and a Texture field) | the tab list; the tab buttons are made from it |
| `InitTabs()` | makes the tab buttons from `mTabs` (not always enough, see 5) |
| `OnTabButtonClicked(int32)` | broadcast when a tab button is clicked (production window: yes; miner window: no) |
| `SetInventoryVisibility(bool Show, bool Animate)` | shows / hides the inventory panel on the right |
| `WindowBody` (NamedSlot) | holds the window's page; its parent is the `WindowHBox` row, next to `mInventorySizeBox` |
| `Widget_TabsContainer` | the tab bar: `mContainer` (CanvasPanel with the buttons), `mButtons` (its own copy of the tab list), `GenerateButtons()`, `SetActiveButton(Button)`, `mButtonSize` (220 x 36) |
| tab button `Widget_SlidingTabs_Button_C` | `mTitleObject` (TextBlock: copy its font for your texts), `mButton` (the plain UButton), `SetTitle(FText)`, `SetIcon(UTexture*)`, `OnClicked(Instigator)` |

The machine is the window's `mInteractObject` (from `UFGInteractWidget`); its display name is the
protected `mDisplayName`, read by reflection.

## 4. Kind A: windows with sliding pages (production machines, HUB)

The window has `Widget_SlidingTabs` with its pages side by side in a HorizontalBox
(`HorizontalBox_1` in `Widget_Manufacturing_C`, `HorizontalBox_25` in `BPW_Hub_C`).

1. **Hook** (C++, `UI/AMWidgetHooks.cpp`): a `UWidgetBlueprintHookData` on the window class,
   `ParentWidgetName` = the pages box, `Direct_Any`, a `UWidgetBlueprintHookSlot_Generic` (fill,
   automatic size). Register it with `UWidgetBlueprintHookManager` from
   `FWorldDelegates::OnPostWorldInitialization` (once). Our page is then the last page.
2. **Tab entry**: in `NativeConstruct` (not `NativeOnInitialized`: the frame is still null then),
   copy the last `mTabs` entry, set its Text to "Automation" and its texture field to our icon.
3. **Buttons**: on the next tick, if the frame has fewer buttons than tabs, call `InitTabs()`.
4. **Clicks**: bind the frame's `OnTabButtonClicked`; for our index, make sure the sliding pages know
   our page (`SetupIndexOffset`, or compute the offset from the previous page) and call
   `SetActiveIndex(Index, Animate)`. Bind `OnActiveTabChanged(Previous, Active)` too.
5. **Inventory**: our page has its own info panel, so hide the inventory one frame after our page
   becomes active (`SetInventoryVisibility(false, true)`), and show it again when going back to the
   page that had it (`mManufacturingTab`); the game does not do that itself when coming from us.

### Two pages of ours in one Kind A window (HUB, tested 5 Nov 2026)

Hook the same widget class twice into the pages box with two widget names (`AM_AutomationTab`,
`AM_OverviewTab`) and choose the page's mode from `GetFName()` in `NativeOnInitialized`. Each page
adds its own `mTabs` entry: **insert it at the page's child index** in the pages box (not at the
end, or the tab order and the page order can differ), and find your tab index again by title before
using it (the other page may have inserted its entry before yours). The tab buttons have a fixed
width (`mButtonSize`): a longer title is scrolled left and right by the game itself, no fix needed.

### A Kind A window shared by two buildings (power switches, tested 5 Nov 2026)

`BPW_PowerSwitch` (`/Game/FactoryGame/Buildable/Factory/PowerSwitch/UI/BPW_PowerSwitch.BPW_PowerSwitch_C`)
is the window of both the Power Switch and the Priority Power Switch. Pages in `HorizontalBox_0`:
the switch page and `BPW_PowerSwitch_PriorityList`. On a plain switch the list page is only
`Hidden` and its tab button (index 1) `Collapsed`: both stay in `mTabs`. Our page goes in as page 2,
like in the production window. If our code ever makes the buttons again, collapse button 1 again
for a plain switch (`EnsureTabButtonExists`). The collapsed button leaves no gap: the tabs container
puts our button at its place (X 220). The building is `mInteractObject` (also `mPowerSwitch`).

## 5. Kind B: one-page windows (miners)

`Widget_ResourceExtractorUI_C` has no sliding pages: `WindowBody` holds one CanvasPanel
(`CanvasPanel_3`) and the frame shows a single tab button as a title.

1. **Hook** into the page (`CanvasPanel_3`), and start **collapsed** (we would otherwise show at 0,0
   inside the miner's page for a frame).
2. On the tick after construct, **move only our widget** into the frame's row (`WindowBody`'s
   parent, `WindowHBox`). **Never reparent the game's page**: moving `CanvasPanel_3` into an overlay
   rebuilt its child widgets and they showed their designer defaults ("999 Nuclear Uranium Waste",
   placeholder icon).
3. **Tab entry**: the window fills `mTabs` in its own construct, after ours, so `mTabs` is empty in
   our `NativeConstruct`. Add the entry on the next tick (retry for a few ticks while empty).
4. **Buttons**: `InitTabs()` does not make a second button here. Copy the frame's `mTabs` into the
   tabs container's `mButtons` (`FArrayProperty::CopyCompleteValue`, same struct) and call its
   `GenerateButtons()`.
5. The buttons come out stretched over the whole bar (anchors 0..1, width 0) and `HitTestInvisible`
   (a title, not a button). Lay them out yourself in the container's canvas: anchors (0,0), no auto
   size, position `i * mButtonSize.X`, size `mButtonSize`, visibility `SelfHitTestInvisible`.
6. Every button gets the window's title and the default icon: call `SetTitle` / `SetIcon` on ours
   (again after each click, in case the window sets them back).
7. **Clicks**: neither the frame's `OnTabButtonClicked` nor the tab button's own `OnClicked` fire
   (the click sound plays). Bind the plain `UButton` inside each tab button (`mButton`,
   `OnClicked.AddUniqueDynamic`), and call the container's `SetActiveButton(Button)` for the
   highlight.
8. **Switching**: show ours = `WindowBody` collapsed, us visible, inventory hidden; back = the
   reverse. Visibility only, nothing is moved.
9. **Size**: our page keeps its own width (the window fits around whichever page shows); its height
   is set to the machine page's height, measured while that page shows (`USizeBox::SetHeightOverride`).
13. **If you need tabs the window was not made for** (sign designs: a changing number of tabs with
    their own buttons), do not fight the game's tab buttons: put your own row of buttons in the
    title bar's canvas (the parent of `Widget_TabsContainer`), right of the window's title. It is
    simpler and fully under your control.
12. **Tab buttons are reused too**: `GenerateButtons` can hand back the same button widgets. Never
    add widgets or bind handlers to a game button without remembering it: keep one handler / one
    added widget per button (a map from the button), bind once, and update its data on rebuild.
11. **Escape hides a window, the X destroys it** (GitHub #5, 8 Dec 2026): never save only in `NativeDestruct`; also save when the window goes off screen, or send on every edit. **Windows are reused** (sign window, tested): on reopening, its variables can still hold the
    previous building for a moment, and it can make its tab buttons again after our setup. Keep a
    watch while open (a timer): set up again if the building changed, bind again if the buttons are
    new; put the frame's `mTabs` back to its own entries when the window closes.
10. Reopening the window (it can be pooled): construct runs again; the setup finds us already in the
    row and only resets to the machine's page.

**Hook parent without knowing the page's name** (tested on the Biomass Burner, `Widget_Generator_C`):
the page panel's name (e.g. `CanvasPanel_3`) cannot be read from the asset (`strings` shows `CanvasPanel`
without its number). Use `EWidgetBlueprintHookParentType::Indirect_Child` with a **named widget inside
the page**, e.g. `Widget_StandbyButton` (every machine window with a standby switch has it): SML hooks
into that widget's parent panel. No slot setup. This saves the dump round for most one-page windows.

Windows done this way (tested): the miner (`Widget_ResourceExtractorUI_C`, hook parent `CanvasPanel_3`)
and the storage containers (`Widget_Storage_C`, hook parent `mInventoryVertBox`, a VerticalBox: no
slot setup, see 8; its frame variable is `WidgetWindowDarkMode`), and the fuel generators
(`Widget_Generator_C`, Indirect_Child on `Widget_StandbyButton`).

### Water Extractor window (6 Nov 2026)

`BPW_ExtractorPump` (`/Game/FactoryGame/Buildable/Factory/WaterPump/UI/`), not the miners' window: Kind B
(one canvas page `CanvasPanel_43` in `WindowBody`: fluid tank, flow gauge, overclock, standby). Hooked like
the generators: Indirect_Child of `Widget_StandbyButton`.

### Valve window (6 Nov 2026)

`BPW_PipeValve` (`.../Factory/PipeValve/UI/`): Kind B, one canvas page, **no standby button**. Hooked as
Indirect_Child of its `mSlider` (page `CanvasPanel_2` in `SizeBox_0`). Its page is small: one-page windows
show our page at least `AMAT_MinSinglePageHeight` (560) high. Pipeline pumps (`Widget_PipelinePump`, page
`CanvasPanel_78`, `mFlowRateGauge`) are **not** automated (decided 6 Nov 2026: little to do, small window).

### Fluid buffer window (6 Nov 2026)

`Widget_PipeStorageTank` (`/Game/FactoryGame/Buildable/Factory/StorageTank/`), the same for the industrial buffer
(to confirm): Kind B, the page is an **overlay** (`Overlay_0` in `WindowBody`: background + `BPW_PipeModule` with
the tank and the flush handle). Hooked as Indirect_Child of `BPW_PipeModule`.

### AWESOME Sink window (6 Nov 2026)

`BPW_ResourceSink` (`.../Factory/ResourceSink/UI/`): Kind B, one page (`CanvasPanel_0` in `SizeBox_0`) with the
standby button: hooked like the generators (Indirect_Child of `Widget_StandbyButton`).

### Railway signal window (7 Nov 2026)

`Widget_RailroadSignal` (`.../Factory/Train/Signal/`), block and path signals: Kind B, one small page (`CanvasPanel_1`
in `SizeBox_0`: signal picture, "Current State"). Hooked as Indirect_Child of `mBackdrop`; our page is at least
560 high (`AMAT_MinSinglePageHeight`).

### Train station window (7 Nov 2026)

`Widget_TrainStationNew` (`.../Factory/Train/Station/`): Kind A, sliding pages in `HorizontalBox_0` (inside
`Widget_SlidingTabs`' `mContent`), hooked like the production window.

### Freight platform windows (7 Nov 2026)

Items: `Widget_Train_DockingStation` (`/Game/FactoryGame/Buildable/-Shared/Widgets/`), one page `CanvasPanel_149`,
hooked as Indirect_Child of its background image `bg`. Fluids: `BPW_Train_DockingStation_Fluid` (same folder),
one page `CanvasPanel_0`, hooked through `BPW_PipeModule` like the fluid buffer.

### Power Storage window (14 Nov 2026, to test)

`BPW_PowerStorage` (`/Game/FactoryGame/Buildable/Factory/PowerStorage/UI/`): Kind B, one canvas page `CanvasPanel_103` in
`WindowBody` (battery bar `BPW_PowerStorageInfo`, power graph `mPowerCircuitGraph`, inventory slot). One tab button
("Power Storage"). Hooked as Indirect_Child of the page background `mWindowBG` (unique name).

### Truck station window (7 Nov 2026, to test)

`Widget_DockingStation` (`/Game/FactoryGame/Buildable/-Shared/Widgets/`): Kind B, one canvas page `CanvasPanel_68`
in `WindowBody` (fuel slot, name field, load / unload `BPW_OnOffSwitch`, "Replace Differing Fuel:" `mForceFluidSwitch`,
inventory; `BPW_FluidTank` for fluids). No standby button. Hooked as Indirect_Child of its background image `mStationBG`.

### Windows with a side list instead of a tab (signs, lights; tested 6 Nov 2026)

For buildings whose settings are the window itself (a sign's design, a light's colour / intensity /
night mode / standby), the mod adds no Automation page: a side list on the left of the window
(`UAMSignTabs`) holds `Default`, one row per alarm (with a bin) and `+ Auto Settings` (the alarm
picker floats over the page, above it). The list goes into the frame's `WindowHBox` (the parent of
`WindowBody`), first; its height is capped at the page's (it scrolls). Selecting a row stores what
the window shows into the row being left and loads the new row into the window's own controls.

| Building | Window | Hook (Indirect_Child of) | Read / load |
|---|---|---|---|
| Signs | `BPW_SignInteractWidget` | `mSaveButton` | `mSignData`, `Set Sign Data` |
| Lights and Light Control Panel (one window) | `BPW_LightsControlPanel` (`/Game/FactoryGame/Buildable/Factory/LightsControlPanel/UI/`) | `mCopyPasteButtons` | `mControlData` (`FLightSourceControlData`), standby `mIsProductionPaused`; load: `SetControlData`, `Set Light Enabled`, `SetIsProductionPaused`, `Update...Selector`, `UpdatePreviewMaterial` |

The light window is one canvas page; the building is `mInteractObject` (street light or panel).
Signs and lights get no underglow.

Code: `UAMAutomationTab::SetupSinglePage`, `RegenerateTabButtons`, `SetOurTabButtonLook`,
`BindSingleTabButtons`, `SelectSingleTab`, `ShowSinglePage` in `UI/AMAutomationTab.cpp`.

## 6. Our own widgets in the game's look

- Build everything in C++ (`UI/AMUIHelpers.cpp`): flat `FSlateColorBrush` colours sampled from game
  screenshots, the game's font copied from a TextBlock of the window (`mRecipeName`, else the tab
  button's `mTitleObject`), small textures made by `Tools/IconSource/make_icons.py` and imported by
  `Tools/create_assets.py`.
- Wide images: set the brush `ImageSize` and put the image in a SizeBox, or they are drawn square.
- Typing capitals live: a `UEditableText` subclass that changes its Slate text while typing; UMG
  `SetText` in the commit event is ignored until the window is reopened.
- Typing in our fields does not close the window with E (tested).

- **Action rows (6 Nov 2026):** one line per action, no background. Only interactive things react to the mouse: the bin and "+ action" are see-through buttons with their hover / pressed box (`AMUI::SetButtonSeeThrough`); the row itself is a plain border (a button row stayed highlighted after a click). A dropdown in it is exactly as high as the row (slot padding 0, `VAlign_Fill`).
- **Our look rule: a text input's box is much darker while typing in it** (darker than the side panel, not black) (`AMUI::MarkAsInputBox` on every input's border; UMG text fields have no focus events, so a ticker checks `HasFocusedDescendants()`).
- A long `AutoWrapText` text still asks for its whole one-line width, and the game window grows to
  it (5 Nov 2026, the joined-grids warning). Give long texts `SetWrapTextAt(width)` (and no auto wrap).

## 7. Other game systems we hooked into (tested)

- **Notifications** stacked at the side: a `UFGPushNotificationWidget` subclass given to
  `UFGGameUI::PushNotificationWidget` (from `AFGHUD::GetGameUI`); fallback `ShowTextNotification`.
- **Sounds**: Wwise `UAkAudioEvent::PostOnActor` called by name through reflection (no Wwise build
  dependency); event paths under `/Game/WwiseAudio/Events/...`.
- **Belts**: `SUBSCRIBE_METHOD` on `UFGFactoryConnectionComponent::Factory_GrabOutput` and
  `Factory_PeekOutput` (call the original first, add our item only if it had nothing). Belts may call
  these from worker threads: keep the hook cheap and lock shared data.
- **Copy / paste settings**: the game's Ctrl+C / Ctrl+V and the windows' Copy / Paste Settings buttons
  all go through `AFGPlayerState::CopyFactoryClipboard(UObject*)` / `PasteFactoryClipboard(UObject*)`
  (hook after them). Machines whose `CanUseFactoryClipboard` is false (storage) only reach
  `AFGCharacterPlayer::ClipboardCopy()` / `ClipboardPaste()` (target: `GetBestUsableActor()`).
  Middle click: `UFGBuildGunStateBuild::SampleClipboardSettingsFromActor(AActor*)`; the build itself:
  `UFGBuildGunStateBuild::InternalConstructHologram` around `AFGBuildableSubsystem::BuildableConstructedGlobalDelegate`.
  The game's `GetClipboardMappingClass` groups all production machines: use the class to match.
  A just-built buildable has no bounds yet when the delegate fires: place things on it a moment later.
  **Signs**: the copy reads the design stored on the sign (the one it shows now), not the window's
  editor; the clipboard object is a `UFGSignClipboardSettings` (`mPrefabSignData`) in the player
  state's `mFactoryClipboard` map. To copy what the editor shows, overwrite that field after
  `CopyFactoryClipboard` with the window's `mSignData` (both by reflection). Pasting between sign
  sizes of the same ratio works then. (Hooking the sign's `CopySettings_Implementation` did nothing:
  that path was not called.)
- **Compass / map icons** (locate, 5 Nov 2026): a local actor implementing `IFGActorRepresentationInterface` (pattern: `AFGBuildableRadarTower`, `UFUNCTION() virtual ... override;`) added with `AFGActorRepresentationManager::CreateAndAddNewRepresentation(actor, true /*local*/, OurRepresentationClass)`. The compass only accepts `UFGResourceNodeRepresentation` for real nodes; to look like an ore, subclass `UFGActorRepresentation` and return `UFGCompassMaterialSettings`' resource material, the resource CDO's `GetCompassHeightAlignment()` (top row), `IsImportantCompassRepresentation` true (kept at the edge), distance text and scale; the appear ping: `mResourceScannerPingEffectMaterial`, scalar `EffectAlpha` 0 -> 1 over the loop time. The material multiplies the icon by the representation colour: white. Find such values by hooking the game's own representation (`SUBSCRIBE_METHOD_VIRTUAL_AFTER` on its `Update...Material`) and logging the dynamic material's `ScalarParameterValues`.
- **Saving without touching the game's objects**: one `AModSubsystem` with `IFGSaveInterface` holds
  all our data, so the mod can be removed and the save still loads.

## 8. Build pitfalls (each one cost a build)

- **SML 3.12 bug (crash at game start):** `UWidgetBlueprintHookSlot_Generic` crashes when the hook's
  parent is a **VerticalBox** (`SetupPanelSlot` calls `HorizontalBoxSlot->SetSize` on null in its
  VerticalBox branch; stack: `UHorizontalBoxSlot::SetSize` < `SetupPanelSlot` < `RegisterWidgetBlueprintHook`).
  Hooking into a VerticalBox: give no `SlotConfiguration` (set the slot in code later), or pick an
  HorizontalBox / Overlay / Canvas parent.
- Game headers are in subfolders of `SML/Source/FactoryGame/Public` (`Buildables/...`): check the
  path before including.

- C4458 / C4459 are errors: no local or parameter named like a base-class member (`Padding`, `Text`)
  or like a global / namespace name (`Button` inside `AMUI`).
- Unity builds merge `.cpp` files: anonymous-namespace helpers need file-specific prefixes.
- No non-ASCII characters in source files.
- No `TMap` in replicated properties or RPC parameters (UHT error): use arrays of key / value structs.
- **"Plugin failed to load because module could not be loaded"** with `GetLastError=127` in
  FactoryGame.log: the mod calls a game function the real game does not export (the starter
  project's header differs, e.g. `AFGBuildableWidgetSign::SetPrefabSignData` has an extra `bool`
  in the header but not in the game). Find it with `Tools/check_exports.py <mod dll> <game dll>`
  (plain Python) and call that function by name through reflection (`FindFunction` + `ProcessEvent`)
  if it is a UFUNCTION.
- **LNK2019 on a game struct's destructor** (e.g. `FInstanceData::~FInstanceData`): copying a struct that has an exported destructor in a game module we do not link. Do not copy it: read the data in place by reflection (`FindFProperty` on the owner, `FScriptArrayHelper`, field properties of the inner struct).
- **`InsertChildAt` / `ShiftChild` do not reorder what is on screen**: on a live panel they change the UMG list only; Slate adds the new child at the end. To put something first in a game panel, the panel's other children would have to be removed and added again after it.
- **`ClipToBounds` on a text block cuts its letters** (the text's box is shorter than the font's glyphs): clip a size box around it instead.
- **A collapsed widget has no geometry**: placing something from `GetCachedGeometry()` of a widget that was collapsed (or just made) gives size 0 and wrong positions. Show it first (render opacity 0), place it on the next tick, then make it visible.
- The window frame is null in `NativeOnInitialized`; do window work in `NativeConstruct` or later.
- **Kind A pages slide by the widths measured when the tabs were set up** (offsets in the log: `offsets 0=0 1=-1310 ...`). A page whose width changes later (a long auto-wrapping text first asking for its one-line width) shifts every page after it: the HUB's Alarms Overview showed cut off on the left (6 Nov 2026, the HUB description widened the Automation page to 1366). Keep page widths fixed: long texts `SetWrapTextAt`.
- **Long labels in fixed-width cells** (a recipe name in a dropdown): `SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis)` did **not** work inside our dropdowns (tested 6 Nov 2026). Cut the text ourselves: `AMUI::SetFittedText(Label, Text, MaxWidth)` measures with the font measure service and ends it in "..." (full text as tooltip).
- **C2664 on `FString::Printf`**: UE checks the format at compile time, so it must be a `TEXT("...")`
  literal, never `bFlag ? TEXT("a %s") : TEXT("b %s")` (6 Nov 2026). Put the choice in an argument:
  `Printf(TEXT("new %s for %s"), bFlag ? TEXT("settings") : TEXT("design"), ...)`. `check_source.py` catches it.
- **C2001 "newline in constant"**: a C++ text written by a Python edit script with `\n` in a normal
  Python string got a real line break. Use raw strings (`r"..."`) in edit scripts, and run
  `python3 Tools/check_source.py` before pushing.

## Drone Port window
Fourth tab "Automation" after Drone Port / This Port / All Ports; actions: delete outgoing items, delete incoming items. Alarms: drone arrives / leaves, busy / idle, input / output full, outgoing / incoming items above / below (pick the item), outgoing / incoming rate above / below (items per minute), fuel, power.

## Smart Splitter, Programmable Splitter and Priority Merger windows (14 Nov 2026)
- Windows: `Widget_SplitterSmart_C`, `Widget_SplitterProgrammable_C`, `Widget_MergerPriority_C`. Single page, no Automation tab: a `Settings: Default / ALARM [bin] / ... / + Auto Settings` list on the left (`UAMSignTabs` in belt mode), hooked as `Indirect_Child` of `mCopyPasteButtons`, like the light window.
- **The windows hold their own copy of the settings** in their widgets; the machine is not the truth while the window is open. Read and load through the window:
  - Merger: three `BPW_PriorityMergerRule_C` (`mPriorityLeft/Center/Right`), each with `mIndex` and `mPriority`. `SetPriority` only sets the number; the lever, label and machine follow the slider's change event (`Slider->SetValue` + the bound `...OnFloatValueChangedEvent` function). `UpdatePriorities()` pushes the widgets onto the machine: never call it to refresh.
  - Splitters: `GenerateRulesArray(out TArray<FSplitterSortRule>)` reads the widgets, `PopulateRules(TArray<FSplitterSortRule>)` adds to them (it does not replace: empty the lists first). Per output: `mSmartLeft/Center/Right` (`BPW_SmartSplitterRule_C`) hold the rules in `mDescriptorListObjects` and the list view `mProgrammableSplitterSettings -> mProgrammableRuleList`. Do not clear `mSmartSplitterRule` (the item picker's own list): the picker then stays empty.
- Output widget indexes and rule items: item `Desc_Wildcard` is "Any", `Desc_None` is an empty rule.

## Alien Power Augmenter window (17 Nov 2026)
One page, title "Alien Power Augmenter" (class `BPW_AlienPower_C`, inside `Widget_Window_DarkMode`). Page body: `WindowBody > mSizeBox > CanvasPanel_0`, which holds `mBG`, `mConsole`, the power graph (`PowerCircuitGraph`: Consum., Production, Max Cons., Capacity, Power Boost), the power storage info and `BPW_ProductionDisplay` (the alien matrix input slot). The machine is `mPowerBooster`. The Automation tab is hooked as a sibling of `mConsole` (unique name).

## Dimensional Depot Uploader window (17 Nov 2026)
One page, title "Dimensional Depot Uploader" (class `BPW_CentralStorage_C`, inside `Widget_Window_DarkMode`). Page body: `WindowBody > mDropArea (Widget_InventorySlot_DropArea_C) > ... > CanvasPanel_56`, holding `mBackdrop`, `mBG`, `mUploadBox` (`mUploadInventory`: the one input slot; `mUploadText` e.g. "No space left in Depot"; `mAmountInCentralStorageText` "183/309": the depot's count / limit of that item), the upload info and `mUploadRateText` ("120 per min"). The Automation tab is hooked as a sibling of `mBackdrop`.

## Power switch sign (17 Nov 2026)
Not a window: the switch's 3D sign. `Build_PowerSwitch_C` draws its tag on two `UFGTextRenderer` components (`mTextFront`, `mTextBack`; also listed in `mFGTextRenderers`), created and updated by its blueprint function `CreateOrUpdate_TextRenderers`, called from the event `OnBuildingTagChanged(hasTag, tag)`. Our "Display text" writes the renderers directly (`UpdateText(0, text)`) and only when they show something else; the switch's own tag is drawn again by calling `OnBuildingTagChanged` with its real tag.

## Resource Well Pressurizer and Resource Well Extractor windows (17 Nov 2026)
Both in `/Game/FactoryGame/Buildable/Factory/FrackingSmasher/UI/`, one page each inside `WindowBody`.
- Pressurizer `BPW_FrackingSmasher_C`, title "Resource Well Pressurizer": page `CanvasPanel_101` with `bg`, `mStandbyButton` (`Widget_StandbyButton_C`), `Widget_Overclock` (clock speed slider, "Target production rate", shard slots).
- Well extractor `BPW_FrackingExtractor_C`: page `CanvasPanel_43` with `DarkBG`, `bg`, `mFluidTank`, `mFlowRateGauge`, `BPW_ProductionDisplay`. No standby button, no clock speed.
The Automation tab is hooked as a sibling of `bg` in both (unique in each window).

### Player inventory (Tab key), tested 6 Dec 2026

Not `Widget_FrankenMenu` (map, recipes...: a guess from the asset names, never even constructed). Found with the
dump's "shown" logger (logs every top-level widget and game window as it opens): `Widget_PlayerInventory_C`
(`/Game/FactoryGame/Character/Player/`). It holds **three** dark frames side by side in `HorizontalBox_0`: the
depot window (`mCentralStorage`, collapsed), the inventory window `mInventoryWindow` (one tab, an empty
`WindowBody`, the slots in the frame's `mInventorySizeBox`) and the equipment window. Treated as a Kind B window:
hooked as Indirect_Child of `mSideMenuVerticalSlot`, then moved into `mInventoryWindow`'s `WindowHBox`. Find the
frame by its name `mInventoryWindow`, not by class (the first frame variable may be another window). The page
height comes from `mInventorySizeBox`, since the body is empty.

**Lesson:** when you do not know which widget a key or a menu opens, run the "shown" logger first instead of
guessing from asset names.
