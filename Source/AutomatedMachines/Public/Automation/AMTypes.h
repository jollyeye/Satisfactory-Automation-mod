// Rules of Automated Machines: what a machine fires, and how it reacts to events.
//
// Kept small on purpose (they are saved): an event is just its name, stored in each rule. The list
// of all events in the world is every name some rule uses, so an event no rule uses is gone by itself.
#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "UObject/SoftObjectPath.h"
#include "AMTypes.generated.h"

class AFGBuildable;
class UFGRecipe;
class UFGItemDescriptor;

/**
 * A status of a machine (a "machine event" in the game). A fire rule fires its event when the status
 * becomes true. New values go at the end only: the values are saved.
 */
UENUM(BlueprintType)
enum class EAMCondition : uint8
{
	OutputFull         UMETA(DisplayName = "Output full"),
	OutputNotFull      UMETA(DisplayName = "Output not full"),
	StartsProducing    UMETA(DisplayName = "Starts producing"),
	StopsProducing     UMETA(DisplayName = "Stops producing"),
	LosesPower         UMETA(DisplayName = "Loses power"),
	GetsPower          UMETA(DisplayName = "Gets power"),
	InputMissing       UMETA(DisplayName = "Input missing"),
	InputAvailable     UMETA(DisplayName = "Input available"),
	Paused             UMETA(DisplayName = "Paused"),
	Resumed            UMETA(DisplayName = "Resumed"),
	ProductivityBelow  UMETA(DisplayName = "Productivity below"),
	ProductivityAbove  UMETA(DisplayName = "Productivity above"),
	RecipeChanged      UMETA(DisplayName = "Recipe changed"),
	InputFull          UMETA(DisplayName = "Input full"),
	InputNotFull       UMETA(DisplayName = "Input not full"),
	WrongInput         UMETA(DisplayName = "Wrong input"),
	InputCorrect       UMETA(DisplayName = "Input correct"),
	StorageFull        UMETA(DisplayName = "Full"),
	StorageNotFull     UMETA(DisplayName = "Not full"),
	StorageEmpty       UMETA(DisplayName = "Empty"),
	StorageNotEmpty    UMETA(DisplayName = "Not empty"),
	FillAbove          UMETA(DisplayName = "Filled above"),
	FillBelow          UMETA(DisplayName = "Filled below"),
	ItemCountAbove     UMETA(DisplayName = "Item count above"),
	ItemCountBelow     UMETA(DisplayName = "Item count below"),
	FuelEmpty          UMETA(DisplayName = "Out of fuel"),
	FuelAvailable      UMETA(DisplayName = "Has fuel"),
	FuelBelow          UMETA(DisplayName = "Fuel below"),
	LoadAbove          UMETA(DisplayName = "Load above"),
	LoadBelow          UMETA(DisplayName = "Load below"),
	FuseBlown          UMETA(DisplayName = "Fuse blown"),
	FuseReset          UMETA(DisplayName = "Fuse reset"),
	// World events: rung by the HUB (its Automation tab), not by machines.
	MilestoneCompleted UMETA(DisplayName = "Milestone completed"),
	// World events of the MAM (its Automation tab).
	ResearchCompleted  UMETA(DisplayName = "Research completed"),
	// Power switches and priority power switches.
	SwitchedOn         UMETA(DisplayName = "Switched on"),
	SwitchedOff        UMETA(DisplayName = "Switched off"),
	// The two power grids of a switch (Power Grid A and B of its window) compared.
	GridAUsesMore      UMETA(DisplayName = "A usage > B usage"),
	GridBUsesMore      UMETA(DisplayName = "A usage < B usage"),
	GridAMakesMore     UMETA(DisplayName = "A power > B power"),
	GridBMakesMore     UMETA(DisplayName = "A power < B power"),
	// Pipeline pumps and valves: the fluid flowing through them (m3/min).
	FlowAbove          UMETA(DisplayName = "Flow above"),
	FlowBelow          UMETA(DisplayName = "Flow below"),
	// AWESOME Sinks: the coupons waiting to be printed (the same for every sink: a world number).
	CouponsAbove       UMETA(DisplayName = "Coupons above"),
	CouponsBelow       UMETA(DisplayName = "Coupons below"),
	// Railway signals: their light, and a train in the block they watch.
	SignalRed          UMETA(DisplayName = "Turns red"),
	SignalGreen        UMETA(DisplayName = "Turns green"),
	TrainInBlock       UMETA(DisplayName = "Train on track"),
	BlockEmpty         UMETA(DisplayName = "Track empty"),
	// Train stations: a train docked at it, gone, its transfer (loading / unloading) done.
	TrainArrives       UMETA(DisplayName = "Train arrives"),
	TrainLeaves        UMETA(DisplayName = "Train leaves"),
	TransferDone       UMETA(DisplayName = "Docking done"),
	// Freight platforms: loading / unloading a docked train.
	PlatformBusy       UMETA(DisplayName = "Busy"),
	PlatformIdle       UMETA(DisplayName = "Not busy"),
	// Truck stations: a vehicle (truck, tractor, explorer) docked at it, gone.
	VehicleArrives     UMETA(DisplayName = "Vehicle arrives"),
	VehicleLeaves      UMETA(DisplayName = "Vehicle leaves"),
	// Truck stations: the transfer rates of their window (items / min, max stacks / min).
	TransferAbove      UMETA(DisplayName = "Transfer rate above"),
	TransferBelow      UMETA(DisplayName = "Transfer rate below"),
	MaxTransferAbove   UMETA(DisplayName = "Max transfer above"),
	MaxTransferBelow   UMETA(DisplayName = "Max transfer below"),
	// Power Storage: the batteries of the power grid it is on, together (one alarm list per grid).
	BatteryAbove       UMETA(DisplayName = "Charge above"),
	BatteryBelow       UMETA(DisplayName = "Charge below"),
	BatteryFull        UMETA(DisplayName = "Batteries full"),
	BatteryEmpty       UMETA(DisplayName = "Batteries empty"),
	BatteryCharging    UMETA(DisplayName = "Charging"),
	BatteryDischarging UMETA(DisplayName = "Discharging"),
	BatteryEmptiesWithin UMETA(DisplayName = "Empties within"),
	OutgoingCountAbove UMETA(DisplayName = "Outgoing items above"),
	OutgoingCountBelow UMETA(DisplayName = "Outgoing items below"),
	IncomingCountAbove UMETA(DisplayName = "Incoming items above"),
	IncomingCountBelow UMETA(DisplayName = "Incoming items below"),
	OutgoingRateAbove  UMETA(DisplayName = "Outgoing rate above"),
	OutgoingRateBelow  UMETA(DisplayName = "Outgoing rate below"),
	IncomingRateAbove  UMETA(DisplayName = "Incoming rate above"),
	IncomingRateBelow  UMETA(DisplayName = "Incoming rate below"),
	DepotCountAbove    UMETA(DisplayName = "Depot items above"),
	DepotCountBelow    UMETA(DisplayName = "Depot items below"),
	// Another mod's condition (a building function named AM_Condition_<Name>, the rule's ModFunction).
	ModCondition       UMETA(DisplayName = "Mod condition"),
	Count              UMETA(Hidden)
};

/** What a machine does when it hears an event. New values go at the end only: the values are saved. */
UENUM(BlueprintType)
enum class EAMAction : uint8
{
	Pause          UMETA(DisplayName = "Pause"),
	Resume         UMETA(DisplayName = "Resume"),
	TogglePause    UMETA(DisplayName = "Pause or resume"),
	SetClockSpeed  UMETA(DisplayName = "Set clock speed"),
	DeleteOutput   UMETA(DisplayName = "Delete output"),
	DeleteInput    UMETA(DisplayName = "Delete input"),
	ChangeRecipe   UMETA(DisplayName = "Change recipe"),
	ShowMessage    UMETA(DisplayName = "Show message"),
	PlaySound      UMETA(DisplayName = "Play sound"),
	DeleteContents UMETA(DisplayName = "Delete contents"),
	// Power switches and priority power switches (Set priority: priority switches only).
	SwitchOn       UMETA(DisplayName = "Turn on"),
	SwitchOff      UMETA(DisplayName = "Turn off"),
	ToggleSwitch   UMETA(DisplayName = "Turn on or off"),
	SetPriority    UMETA(DisplayName = "Set priority"),
	// Pipeline pumps and valves: the flow limit of their window (m3/min).
	SetFlowLimit   UMETA(DisplayName = "Set flow limit"),
	// Valves: empties the whole pipe network it is part of (like the pipes' Flush button).
	FlushNetwork   UMETA(DisplayName = "Flush pipe network"),
	// Fluid buffers: empties the buffer only (its network keeps its fluid).
	FlushBuffer    UMETA(DisplayName = "Flush buffer"),
	// Railway signals: held red for trains entering through it, and let go.
	BlockSignal    UMETA(DisplayName = "Block"),
	UnblockSignal  UMETA(DisplayName = "Unblock"),
	// Train stations: the text on the station's own display (Message; empty: its name). The station
	// keeps its name. (StationName: not offered any more, kept so saves keep their numbers.)
	StationText    UMETA(DisplayName = "Display text"),
	StationName    UMETA(DisplayName = "Display its name"),
	// Freight platforms: load into trains, unload from them.
	LoadMode       UMETA(DisplayName = "Load mode"),
	UnloadMode     UMETA(DisplayName = "Unload mode"),
	// Machines with the Output overflow option: switch it on / off.
	OverflowOn     UMETA(DisplayName = "Output overflow on"),
	OverflowOff    UMETA(DisplayName = "Output overflow off"),
	// Truck stations: their "Replace Differing Fuel" switch.
	ReplaceFuelOn  UMETA(DisplayName = "Replace differing fuel on"),
	ReplaceFuelOff UMETA(DisplayName = "Replace differing fuel off"),
	// Drone ports: empty one of the two buffers.
	DeleteOutgoing UMETA(DisplayName = "Delete outgoing items"),
	DeleteIncoming UMETA(DisplayName = "Delete incoming items"),
	// Production machines with Somersloop slots: the amplification level (Value: the multiplier,
	// 1 = none, up to 2), limited to what the Somersloops placed in the machine allow.
	SetAmplification UMETA(DisplayName = "Somersloop amplification"),
	// World action (HUB): every player gets the machine that triggered the event on the compass and map.
	PointToTrigger UMETA(DisplayName = "Point to the machine"),
	// Machine action: every player gets this machine on the compass and map.
	PointToThis    UMETA(DisplayName = "Point to this machine"),
	// Truck stations: hold the vehicles that dock here (their autopilot off), release them (on).
	HoldVehicles   UMETA(DisplayName = "Hold vehicles here"),
	ReleaseVehicles UMETA(DisplayName = "Release vehicles"),
	// Another mod's action (a building function named AM_Action_<Name>, the rule's ModFunction); with an
	// on / off switch: ModAction is on, ModActionOff off.
	ModAction      UMETA(DisplayName = "Mod action"),
	ModActionOff   UMETA(DisplayName = "Mod action (off)"),
	Count          UMETA(Hidden)
};

/** "Fire <Event> when <Condition>" */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMFireRule
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	FString Event;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	EAMCondition Condition = EAMCondition::OutputFull;

	/** The number of conditions that need one (productivity %), else unused. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	float Value = 0.f;

	/** The item of conditions that count one (Item count above / below), else null. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	TSubclassOf<UFGItemDescriptor> Item;

	/** Mod condition: the building's function (AM_Condition_<Name>). */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	FName ModFunction;
};

/** "<Action> when event <Event>" */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMReactionRule
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	EAMAction Action = EAMAction::Pause;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	FString Event;

	/** The number of actions that need one (clock speed %, priority), else unused. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	float Value = 0.f;

	/** The recipe of "Change recipe", else unused. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	TSubclassOf<UFGRecipe> Recipe;

	/** The text of "Show message" (empty: machine and alarm), else unused. */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	FString Message;

	/** Mod action: the building's function (AM_Action_<Name>). */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	FName ModFunction;

	/**
	 * AND (18 Nov 2026): more events that must be active too. The action runs when one of
	 * Event / AndEvents is triggered while all the others are active (an event is active while one
	 * of the conditions triggering it is true). Empty: Event alone, as before. Sorted, no duplicates.
	 */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	TArray<FString> AndEvents;
};

/** A wrong item taken off a machine's input belt, waiting to leave on its output belt (saved). */
USTRUCT()
struct AUTOMATEDMACHINES_API FAMHeldItem
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	TObjectPtr<AFGBuildable> Machine;

	UPROPERTY(SaveGame)
	TSubclassOf<UFGItemDescriptor> Item;
};

/** Switches of a machine (the Options section of its Automation tab). */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMMachineOptions
{
	GENERATED_BODY()

	/**
	 * A wrong item blocking an input belt is taken off the belt and put in the empty output slot,
	 * so the output belt carries it away and the input belt moves again.
	 */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	bool bPassWrongItems = false;

	/**
	 * A right item (an ingredient) blocking an input belt because its input slot is full is taken off
	 * the belt and put on the output belt the same way: the input belt keeps moving.
	 */
	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "Automation")
	bool bPassExtraItems = false;

	bool IsDefault() const { return !bPassWrongItems && !bPassExtraItems; }
	bool operator==(const FAMMachineOptions& Other) const { return bPassWrongItems == Other.bPassWrongItems && bPassExtraItems == Other.bPassExtraItems; }
};

/** One text or icon of a sign design (maps cannot be replicated or sent in RPCs, so key / value pairs). */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMSignText
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Key;

	UPROPERTY(SaveGame)
	FString Value;
};

USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMSignIcon
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Key;

	UPROPERTY(SaveGame)
	int32 Id = 0;
};

/**
 * A sign's design for an alarm (the game's sign data, in fields our save keeps): when the alarm
 * rings, the sign shows it. Event empty: the sign's normal design.
 */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMSignDesign
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Event;

	UPROPERTY(SaveGame)
	FSoftClassPath Layout;

	UPROPERTY(SaveGame)
	TArray<FAMSignText> Texts;

	UPROPERTY(SaveGame)
	TArray<FAMSignIcon> Icons;

	UPROPERTY(SaveGame)
	FLinearColor Foreground = FLinearColor::Black;

	UPROPERTY(SaveGame)
	FLinearColor Background = FLinearColor::Black;

	UPROPERTY(SaveGame)
	FLinearColor Auxiliary = FLinearColor::Black;

	UPROPERTY(SaveGame)
	float Emissive = 0.f;

	UPROPERTY(SaveGame)
	float Glossiness = 0.f;

	UPROPERTY(SaveGame)
	TSubclassOf<UObject> SignType;
};

/**
 * A light's settings for an alarm (lights and light control panels, the game's light window): when
 * the alarm rings, the light switches to them. Event empty: the light's normal settings.
 */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMLightSetting
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Event;

	/** Which of the game's light colour slots (0..6). */
	UPROPERTY(SaveGame)
	int32 ColorSlot = 0;

	/** 0.1 .. 1, like the game's slider. */
	UPROPERTY(SaveGame)
	float Intensity = 1.f;

	/** Night mode: lit only at night. */
	UPROPERTY(SaveGame)
	bool bNightMode = false;

	/** On (not in standby). */
	UPROPERTY(SaveGame)
	bool bEnabled = true;
};

/**
 * Settings of a smart / programmable splitter or a priority merger for one alarm (or the normal
 * settings, no event): a splitter's sort rules (an item and the output it goes to, side by side in the
 * two arrays), a merger's priority per input.
 */
/** When an event was last triggered (Events Overview): UTC ticks of FDateTime, so it means the same after loading. */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMEventStamp
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Event;

	UPROPERTY(SaveGame)
	int64 UtcTicks = 0;
};

USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMBeltSetting
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	FString Event;

	UPROPERTY(SaveGame)
	TArray<TSubclassOf<UFGItemDescriptor>> RuleItems;

	UPROPERTY(SaveGame)
	TArray<int32> RuleOutputs;

	UPROPERTY(SaveGame)
	TArray<int32> Priorities;
};

/** All rules of one machine. Machines without rules have no entry at all. */
USTRUCT(BlueprintType)
struct AUTOMATEDMACHINES_API FAMMachineRules
{
	GENERATED_BODY()

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Automation")
	TObjectPtr<AFGBuildable> Machine = nullptr;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Automation")
	TArray<FAMFireRule> Fires;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Automation")
	TArray<FAMReactionRule> Reactions;

	UPROPERTY(SaveGame, BlueprintReadOnly, Category = "Automation")
	FAMMachineOptions Options;

	/** Signs: a design per alarm, the normal design, and the alarm whose design shows now (empty: normal). */
	UPROPERTY(SaveGame)
	TArray<FAMSignDesign> SignDesigns;

	UPROPERTY(SaveGame)
	FAMSignDesign SignNormal;

	UPROPERTY(SaveGame)
	FString SignShowing;

	/** Lights: settings per alarm, the normal settings, and the alarm whose settings show now (empty: normal). */
	UPROPERTY(SaveGame)
	TArray<FAMLightSetting> LightSettings;

	UPROPERTY(SaveGame)
	FAMLightSetting LightNormal;

	UPROPERTY(SaveGame)
	FString LightShowing;

	/** Splitters and priority mergers: settings per alarm, the normal settings, and the alarm showing now (empty: normal). */
	UPROPERTY(SaveGame)
	TArray<FAMBeltSetting> BeltSettings;

	UPROPERTY(SaveGame)
	FAMBeltSetting BeltNormal;

	UPROPERTY(SaveGame)
	FString BeltShowing;

	/**
	 * Train stations: the text our Display text puts on the station's display (empty: its name). Only
	 * the display's picture changes (on every machine, from this replicated value): the station keeps
	 * its name, and nothing of it is in the game's own data.
	 */
	UPROPERTY(SaveGame)
	FString StationTextShown;

	/** Railway signals: held red by our Block action. */
	UPROPERTY(SaveGame)
	bool bSignalBlocked = false;

	/**
	 * Truck stations: Hold vehicles here is on (a vehicle docking here gets its autopilot off). No list
	 * of vehicles is kept: releasing finds them at the station (see UpdateHeldVehicles).
	 */
	UPROPERTY(SaveGame)
	bool bHoldVehicles = false;

	bool IsEmpty() const { return Fires.Num() == 0 && Reactions.Num() == 0 && Options.IsDefault() && SignDesigns.Num() == 0 && LightSettings.Num() == 0 && BeltSettings.Num() == 0; }
};

namespace AMRules
{
	/** Event names are uppercase, without spaces at the ends (and without "|", used in group keys). */
	AUTOMATEDMACHINES_API FString NormalizeEventName(const FString& Name);

	/** AND: whether an action listens to Event (its own event or one of its AND events). */
	AUTOMATEDMACHINES_API bool ReactionUses(const FAMReactionRule& Rule, const FString& Event);

	/**
	 * The actions' group in the UI: one per event and AND set. Its key is "EVENT|AND1|AND2" (the AND
	 * events sorted); a plain event's key is its name.
	 */
	AUTOMATEDMACHINES_API FString GroupKey(const FAMReactionRule& Rule);
	AUTOMATEDMACHINES_API void SplitGroupKey(const FString& Key, FString& OutEvent, TArray<FString>& OutAndEvents);
	/** "PLATES BACKED UP and POWER LOW". */
	AUTOMATEDMACHINES_API FString GroupLabel(const FString& Key);

	/** Text shown in the UI for a condition / an action. */
	AUTOMATEDMACHINES_API FText GetConditionText(EAMCondition Condition);
	AUTOMATEDMACHINES_API FText GetActionText(EAMAction Action);

	/** Explanations for the info panel of the Automation tab. */
	AUTOMATEDMACHINES_API FText GetConditionDescription(EAMCondition Condition);
	AUTOMATEDMACHINES_API FText GetActionDescription(EAMAction Action);

	/**
	 * Conditions / actions that need a number (a percentage). Their label for the number field, its
	 * allowed range and the value a new rule starts with.
	 */
	struct FValueInfo
	{
		bool bNeeded = false;
		const TCHAR* Label = TEXT("");
		float Min = 0.f;
		float Max = 100.f;
		float Default = 0.f;
		/** Shown after the number field ("%", or nothing for a count). */
		const TCHAR* Unit = TEXT("%");
	};
	AUTOMATEDMACHINES_API FValueInfo GetConditionValueInfo(EAMCondition Condition);
	AUTOMATEDMACHINES_API FValueInfo GetActionValueInfo(EAMAction Action);

	/**
	 * Machine events / actions this machine has (Machine null: all of them). Production machines
	 * have all; miners have no input and no recipe.
	 */
	AUTOMATEDMACHINES_API bool IsConditionAvailable(EAMCondition Condition, const UObject* Machine);
	AUTOMATEDMACHINES_API bool IsActionAvailable(EAMAction Action, const UObject* Machine);

	/** Events / actions of power switches (Switched on / off; Turn on / off, Set priority). */
	AUTOMATEDMACHINES_API bool IsSwitchCondition(EAMCondition Condition);

	/** A valve: a pipeline pump without power (pumps themselves are not automated). */
	AUTOMATEDMACHINES_API bool IsValve(const UObject* Machine);

	/** Events / actions of railway signals. */
	AUTOMATEDMACHINES_API bool IsSignalCondition(EAMCondition Condition);
	AUTOMATEDMACHINES_API bool IsSignalAction(EAMAction Action);

	/** A freight platform for fluids (it has pipe connections), not items. */
	AUTOMATEDMACHINES_API bool IsFluidPlatform(const UObject* Machine);
	/** A truck station that holds fluid instead of items. */
	AUTOMATEDMACHINES_API bool IsFluidTruckStation(const UObject* Machine);

	/**
	 * Two actions that make no sense together under one alarm: the same action twice (two messages),
	 * or two of a kind (Pause / Resume / Pause or resume; Turn on / Turn off / Turn on or off).
	 */
	AUTOMATEDMACHINES_API bool ActionsConflict(EAMAction A, EAMAction B);
	AUTOMATEDMACHINES_API bool IsSwitchAction(EAMAction Action);

	/** True if the machine has the Options section's "Pass wrong items through" (it has input belts). */
	AUTOMATEDMACHINES_API bool HasPassWrongItems(const UObject* Machine);

	/** Machine events that count one item (Item count above / below): the row gets an item picker. */
	AUTOMATEDMACHINES_API bool ConditionNeedsItem(EAMCondition Condition);

	/** Actions that need a recipe (Change recipe). */
	AUTOMATEDMACHINES_API bool ActionNeedsRecipe(EAMAction Action);

	/** Actions that have a text (Show message). */
	AUTOMATEDMACHINES_API bool ActionNeedsMessage(EAMAction Action);

	/**
	 * World actions do nothing to a machine (Show message): they are set in the HUB terminal's
	 * Automation tab, not on machines.
	 */
	AUTOMATEDMACHINES_API bool IsWorldAction(EAMAction Action);

	/** A world event: only the HUB rings it (e.g. a milestone is completed); machines never offer it. */
	AUTOMATEDMACHINES_API bool IsWorldCondition(EAMCondition Condition);

	/** A world event of the MAM (its tab), not of the HUB. */
	AUTOMATEDMACHINES_API bool IsMamCondition(EAMCondition Condition);

	/** Longest message text kept. */
	constexpr int32 MaxMessageLength = 120;

	/** Actions that play one of the sounds below (Play sound); the sound's number is the rule's Value. */
	AUTOMATEDMACHINES_API bool ActionNeedsSound(EAMAction Action);

	/** Somersloop amplification: its value is picked from the machine's levels (a dropdown). */
	AUTOMATEDMACHINES_API bool ActionNeedsAmplification(EAMAction Action);

	/**
	 * Actions that set a state (on / off, a number, a choice) rather than do something once: added or
	 * changed while their event is active, they apply at once (on that machine). Not one-shot actions
	 * (delete, flush, message, sound, point to, toggles) nor Change recipe (it empties the slots).
	 * Another mod's: those with an on / off switch, a number or a list of choices.
	 */
	AUTOMATEDMACHINES_API bool IsSettingAction(EAMAction Action, const UObject* Machine, FName ModFunction);

	/** Another mod's action or condition (docs/MODDING.md). */
	AUTOMATEDMACHINES_API bool IsModAction(EAMAction Action);
	AUTOMATEDMACHINES_API bool IsModCondition(EAMCondition Condition);
	/** A rule's name as shown: a mod's own name for its condition / action, else the usual one. */
	AUTOMATEDMACHINES_API FText GetRuleConditionText(const FAMFireRule& Rule, const UObject* Machine);
	AUTOMATEDMACHINES_API FText GetRuleConditionDescription(const FAMFireRule& Rule, UObject* Machine);
	AUTOMATEDMACHINES_API FText GetRuleActionText(const FAMReactionRule& Rule, const UObject* Machine);
	AUTOMATEDMACHINES_API FText GetRuleActionDescription(const FAMReactionRule& Rule, UObject* Machine);
	/** How many Somersloop slots the machine has (0: none, or not a production machine). */
	AUTOMATEDMACHINES_API int32 GetAmplificationSlots(const UObject* Machine);
	/** The multiplier of level Step of Slots (1 + Step / Slots: 1x, 1.25x ... 2x). */
	AUTOMATEDMACHINES_API float GetAmplificationLevel(int32 Step, int32 Slots);
	/** The nearest step (0..Slots) to a multiplier. */
	AUTOMATEDMACHINES_API int32 GetAmplificationStep(float Multiplier, int32 Slots);
	/** "1.5x" */
	AUTOMATEDMACHINES_API FString GetAmplificationLabel(float Multiplier);

	/**
	 * Actions whose value is picked in a dropdown of named choices (the Play sound dropdown): Somersloop
	 * amplification (the machine's levels) and the point-to actions (their icon). Index <-> stored Value.
	 */
	// Another mod's action taking an enum (ModFunction on Machine) has its names as choices too.
	AUTOMATEDMACHINES_API bool ActionHasChoices(EAMAction Action, const UObject* Machine = nullptr, FName ModFunction = NAME_None);
	AUTOMATEDMACHINES_API int32 GetActionChoiceCount(EAMAction Action, const UObject* Machine, FName ModFunction = NAME_None);
	AUTOMATEDMACHINES_API FString GetActionChoiceLabel(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction = NAME_None);
	AUTOMATEDMACHINES_API FString GetActionChoiceInfo(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction = NAME_None);
	AUTOMATEDMACHINES_API int32 GetActionChoiceIndex(EAMAction Action, float Value, const UObject* Machine, FName ModFunction = NAME_None);
	AUTOMATEDMACHINES_API float GetActionChoiceValue(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction = NAME_None);

	/** Point-to actions: their icon (the Value): the machine's own, or one of the game's sign icons. */
	enum class EPointIcon : uint8
	{
		Machine, Droplet, Radiation, ThumbsUp, ThumbsDown, Stop, StorageCrate, Power, Warning, FicsitCheck,
		Recycle, Trash, QuestionMark, Count
	};
	AUTOMATEDMACHINES_API bool IsPointAction(EAMAction Action);
	AUTOMATEDMACHINES_API EPointIcon GetPointIcon(float Value);
	/** "Thumbs up" */
	AUTOMATEDMACHINES_API FString GetPointIconLabel(EPointIcon Icon);

	/** A few short sounds of the game for Play sound (Wwise events). */
	struct FSound
	{
		const TCHAR* Label;
		const TCHAR* EventPath;
		const TCHAR* Description;
	};
	AUTOMATEDMACHINES_API const TArray<FSound>& GetSounds();

	/** The sound of a rule's value (clamped to the list). */
	AUTOMATEDMACHINES_API int32 GetSoundIndex(float Value);

	/** "2 Iron Ingot -> 1 Iron Plate" (fluids in m3). */
	AUTOMATEDMACHINES_API FText DescribeRecipe(const UObject* WorldContext, TSubclassOf<UFGRecipe> Recipe);

	/** The value clamped to the allowed range (or the default if it is not set yet). */
	AUTOMATEDMACHINES_API float CleanValue(const FValueInfo& Info, float Value);
}
