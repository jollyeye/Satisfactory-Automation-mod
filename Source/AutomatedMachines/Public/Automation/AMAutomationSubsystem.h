// The mod's one save object: every machine's rules, and the engine that runs them.
//
// Uninstall-safe: the game's machines are never changed. All our data is in this actor; if the mod
// is removed, the game drops this actor from the save and every machine loads as normal.
//
// Runs on the server (it is replicated so clients can show the rules). A few times a second it
// checks each machine's fire rules; when a condition becomes true it fires the event, and every
// machine with a reaction to that event acts at once.
#pragma once

#include "CoreMinimal.h"
#include "Subsystem/ModSubsystem.h"
#include "FGSaveInterface.h"
#include "Automation/AMTypes.h"
#include "AMAutomationSubsystem.generated.h"

class AFGBuildable;
class AFGBuildableFactory;

/** An event was triggered (the event's name, the machine that triggered it or null). Server only. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAMOnEventTriggered, const FString&, Event, AActor*, Source);

UCLASS()
class AUTOMATEDMACHINES_API AAMAutomationSubsystem : public AModSubsystem, public IFGSaveInterface
{
	GENERATED_BODY()

public:
	AAMAutomationSubsystem();

	/** The subsystem of this world, or null (e.g. not spawned yet). */
	static AAMAutomationSubsystem* Get(const UObject* WorldContext);

	/** Registers the subsystem class with SML in every game world (call once at module startup). */
	static void InstallRegistration();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void Tick(float DeltaSeconds) override;

	// IFGSaveInterface
	virtual bool ShouldSave_Implementation() const override { return true; }
	virtual void PreSaveGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
	virtual void PostLoadGame_Implementation(int32 SaveVersion, int32 GameVersion) override;
	virtual void PostSaveGame_Implementation(int32 SaveVersion, int32 GameVersion) override;

	/** The rules of a machine, or null if it has none. */
	const FAMMachineRules* FindRules(const AFGBuildable* Machine) const;

	/** Replaces a machine's rules and options (server only). Empty event names are dropped, names are made uppercase. */
	void SetRules(AFGBuildable* Machine, const TArray<FAMFireRule>& Fires, const TArray<FAMReactionRule>& Reactions, const FAMMachineOptions& Options);

	/** Every event name in use, sorted. */
	TArray<FString> GetAllEventNames() const;

	/** How many machines ring this event, and how many act on it. */
	void CountEventUses(const FString& Event, int32& OutRingers, int32& OutActors) const;

	/** When Event was last triggered (FDateTime UTC ticks), 0 if never (since the stamps were kept). */
	int64 GetLastTriggered(const FString& Event) const;

	/**
	 * Live state of a machine's condition (its row Index) at the last check: 1 true, 0 false, -1 unknown
	 * (not checked yet, a world condition, or a client in multiplayer: the checks run on the server).
	 * Power Storage: the grid's battery that checks for all of them.
	 */
	int8 GetConditionState(const AActor* Machine, int32 Index) const;

	/** Every machine with rules. */
	const TArray<FAMMachineRules>& GetAllMachines() const { return mMachines; }

	/** Fires an event now: every machine that reacts to it acts, and the world actions run (server only). */
	void FireEvent(const FString& Event, const AActor* Ringer = nullptr, const FString& RungBy = FString());

	/** Actions of the whole world (the HUB terminal's Automation tab): they need no machine. */
	const TArray<FAMReactionRule>& GetWorldActions() const { return mWorldActions; }

	/** Alarms the world rings (the HUB terminal's Automation tab): world events, e.g. a milestone completed. */
	const TArray<FAMFireRule>& GetWorldFires() const { return mWorldFires; }

	/**
	 * Replaces a sign's designs (server only): its normal design and one per alarm. The sign then
	 * shows the design it should (a second later, after the game's own save of the open window).
	 * No designs: the sign gets its normal design back and its entry goes.
	 */
	void SetSignDesigns(class AFGBuildableWidgetSign* Sign, const FAMSignDesign& Normal, const TArray<FAMSignDesign>& Designs);

	/**
	 * The same for a light or light control panel (server only): its normal settings and one per
	 * alarm. The light then gets the settings it should have (a second later, after the window's own
	 * changes). No settings: the normal ones, and the entry goes.
	 */
	void SetLightSettings(AFGBuildable* Light, const FAMLightSetting& Normal, const TArray<FAMLightSetting>& Settings);

	/** Gives a light some settings now (server only): the window shows another row of its list. */
	void PreviewLight(AFGBuildable* Light, const FAMLightSetting& Setting);

	/**
	 * The same for a smart / programmable splitter or a priority merger (server only): its normal
	 * settings and one per alarm. No settings: the normal ones, and the entry goes.
	 */
	void SetBeltSettings(AFGBuildable* Machine, const FAMBeltSetting& Normal, const TArray<FAMBeltSetting>& Settings);

	/** Gives a splitter / merger some settings now (server only): the window shows another row of its list. */
	void PreviewBelt(AFGBuildable* Machine, const FAMBeltSetting& Setting);

	/**
	 * Removes an alarm (server only): bRingers = the machines' alarm rows with this name; else every
	 * action with it (machines, the HUB) and every sign design for it. OnlyMachine: from that one
	 * machine only; bOnlyHub: from the HUB's actions only (the overview's per-machine bins).
	 */
		void ClearAlarm(const FString& Event, bool bRingers, const AActor* OnlyMachine = nullptr, bool bOnlyHub = false, bool bMam = false);

	/** Replaces the world actions (server only). Only world actions are kept. */
	/**
	 * The world's alarms and actions from one tab: the HUB's (bMam false: its world alarms and the
	 * world actions) or the MAM's (bMam true: its world alarms only). The other tab's alarms are kept.
	 */
	void SetWorldRules(const TArray<FAMFireRule>& Fires, const TArray<FAMReactionRule>& Actions, bool bMam = false);

	/** True if this machine type can be automated (for now: Smelter, Constructor and other manufacturers). */
	static bool CanAutomate(const AActor* Machine);

	/** Broadcast whenever any machine's rules change (on the server and, through replication, on clients). */
	FSimpleMulticastDelegate OnRulesChanged;

	/** Every event triggered, by anything (other mods can listen: docs/MODDING.md). Server only. */
	UPROPERTY(BlueprintAssignable, Category = "Automated Machines")
	FAMOnEventTriggered OnEventTriggered;

	/** The event is active right now (a condition triggering it is met, or it was triggered this check). */
	bool IsEventActive(const FString& Event) const { return mActiveEvents.Contains(Event); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION()
	void OnRep_Machines();

	/** Server: every new buildable (for middle-click sampled automation, AMClipboard). */
	UFUNCTION()
	void OnBuildableConstructed(AFGBuildable* Buildable);

private:
	/** Shows on a sign the design it should show now (its alarm's, or the normal one). */
	void ShowCurrentSignDesign(class AFGBuildableWidgetSign* Sign);

	/** Gives a light the settings it should have now (its alarm's, or the normal ones). */
	void ShowCurrentLightSetting(AFGBuildable* Light);

	/** The same for a splitter / merger. */
	void ShowCurrentBeltSetting(AFGBuildable* Machine);

	/** Removes entries of dismantled machines and entries without rules. Returns true if any were removed. */
	bool RemoveInvalidEntries();

	/** Checks every fire rule; fires the events whose condition just became true. */
	void EvaluateFireRules();

	/**
	 * Power Storage: the alarm list is one per power grid. A battery's list replaces the others' of
	 * its grid (editing); when grids join, every battery gets all their alarms together (merging).
	 */
	void ShareBatteryAlarms(const AFGBuildable* Source);
	void MergeBatteryGrids();
	void StoreBatteryAlarms(AFGBuildable* Battery, const TArray<FAMFireRule>& Fires);

	/** bRecipeChanged: the machine's recipe changed since the last check. */
	static bool IsConditionTrue(const AFGBuildableFactory* Factory, const FAMFireRule& Rule, bool bRecipeChanged);

	/** The same for a power switch / priority power switch (not a factory). */
	static bool IsSwitchConditionTrue(const class AFGBuildableCircuitSwitch* Switch, const FAMFireRule& Rule);
	static bool IsOutputFull(const AFGBuildableFactory* Factory);
	static bool IsInputMissing(const AFGBuildableFactory* Factory);
	static bool IsInputFull(const AFGBuildableFactory* Factory);

	/** How full a storage container is, 0..1 (0 for other machines). */
	static float GetFillLevel(const AFGBuildableFactory* Factory);

	/** Fuel generators: no fuel left, fuel items in the slot, load 0..1, the grid's fuse blown. */
	static bool IsOutOfFuel(const AFGBuildableFactory* Factory);
	static int32 CountFuel(const AFGBuildableFactory* Factory);
	static float GetLoad(const AFGBuildableFactory* Factory);
	static bool IsFuseBlown(const AFGBuildableFactory* Factory);

	/** A storage container: an input belt has an item waiting that does not fit. */
	static bool IsBeltBlocked(const AFGBuildableFactory* Factory);

public:
	/** How many of an item a storage container holds (0 for other machines). */
	static int32 CountItem(const AFGBuildableFactory* Factory, TSubclassOf<class UFGItemDescriptor> Item);

private:

	/**
	 * A wrong item at the end of an input belt (OutBelt: that belt's end, OutItem: the item), or a
	 * wrong fluid in an input pipe (OutBelt null). False if the machine has no recipe.
	 */
	static bool FindWrongInput(const AFGBuildableFactory* Factory, class UFGFactoryConnectionComponent** OutBelt, struct FInventoryItem* OutItem);

	/**
	 * "Pass wrong items through": takes a wrong item off an input belt; it waits (not in any slot)
	 * until the output belt finds the machine has nothing of its own to give, then goes out on it.
	 */
	static void TakeWrongItem(AFGBuildableFactory* Factory);

	/**
	 * A right item (an ingredient) at the end of an input belt while its input slot is full: it waits
	 * on the belt (OutBelt: that belt's end, OutItem: the item). Manufacturers only.
	 */
	static bool FindExtraInput(const AFGBuildableFactory* Factory, class UFGFactoryConnectionComponent** OutBelt, struct FInventoryItem* OutItem);

	/** "Pass extra items through": like TakeWrongItem, for an item that does not fit in its full slot. */
	static void TakeExtraItem(AFGBuildableFactory* Factory);

	/** Lets output belts take a machine's waiting wrong item (hooks on the game's belt connections). */
	static void InstallOutputHooks();

	/** The waiting wrong items, only while saving and loading. */
	UPROPERTY(SaveGame)
	TArray<FAMHeldItem> mHeldItems;
	void ApplyAction(AFGBuildableFactory* Factory, const FAMReactionRule& Rule);

	/** Runs one of a machine's actions (its event was triggered, or it was edited while its event is active). */
	void RunReaction(FAMMachineRules& Entry, const FAMReactionRule& Rule);

	/** Turn on / off, Set priority on a power switch. */
	void ApplySwitchAction(class AFGBuildableCircuitSwitch* Switch, const FAMReactionRule& Rule);

	/** Shows a message on the screen of every player (runs on the server and on every client). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastShowMessage(const FString& Title, const FString& Body);

	/** Plays a sound of AMRules::GetSounds for every player (runs on the server and on every client). */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPlaySound(uint8 SoundIndex);

	/** Point to the machine / Point to this machine: every player gets Machine on the compass and map. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastPointTo(AActor* Machine, uint8 Icon);

	/** The machine's name, e.g. "Constructor". */
	static FString GetMachineName(const AActor* Machine);

	/** Destroys every item in an inventory, slot by slot (the slots keep their settings). Returns how many slots had items. */
	static int32 DeleteAllItems(class UFGInventoryComponent* Inventory);

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Machines)
	TArray<FAMMachineRules> mMachines;

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Machines)
	TArray<FAMReactionRule> mWorldActions;

	UPROPERTY(SaveGame, ReplicatedUsing = OnRep_Machines)
	TArray<FAMFireRule> mWorldFires;

	/**
	 * AND: the events active at the last check (one of the conditions triggering them is true), and
	 * the AND actions already run in this check (two of their events triggered at once: once).
	 */
	TSet<FString> mActiveEvents;
	TSet<const FAMReactionRule*> mAndRanThisCheck;

	/** Whether Rule acts on Event now: its event, or (AND) one of its events with all the others active. */
	bool Hears(const FAMReactionRule& Rule, const FString& Event);

	/** When each event was last triggered (the Events Overview's Last triggered column). */
	UPROPERTY(SaveGame, Replicated)
	TArray<FAMEventStamp> mEventStamps;

	/** Server: the game's schematic manager tells us about milestones (bound once it exists). */
	void BindWorldEvents();
	FTimerHandle mBindWorldEventsTimer;

	UFUNCTION()
	void OnSchematicPurchased(TSubclassOf<class UFGSchematic> Schematic);

	UFUNCTION()
	void OnResearchCompleted(TSubclassOf<class UFGSchematic> Schematic);

	bool bMilestonesBound = false;
	bool bResearchBound = false;

	/** Rings the world alarms with this world event (rung by the HUB). */
	void FireWorldEvent(EAMCondition Condition, const FString& Detail);

	/** Runs one world action; Ringer is the machine that rang the alarm. */
	void ApplyWorldAction(const FAMReactionRule& Rule, const AActor* Ringer, const FString& RungBy = FString());

	/** Older saves had world actions on machines: move them to the world actions. */
	void MoveWorldActionsFromMachines();

	/** A cleaned copy of a rule (name in capitals, value in range, unused fields cleared). */
	static FAMReactionRule CleanReaction(const FAMReactionRule& Rule);

	/** States left by actions that are gone: a signal unblocked, a station's display text cleared. */
	void ReleaseActionStates(FAMMachineRules& Entry);

	/** Truck stations with Hold vehicles here on: the vehicles docked there get their autopilot off. Every check. */
	void UpdateHeldVehicles();
	/**
	 * Gives the autopilot back to the vehicles waiting at a station: autopilot off, no driver, this
	 * station their route's current stop, within 30 m of it.
	 */
	void ReleaseHeldVehicles(FAMMachineRules& Entry, const TCHAR* Why);

	/**
	 * Last known value of each fire rule's condition, per machine (not saved: after loading, a
	 * condition that is already true fires once, so reacting machines catch up).
	 * -1 = unknown, 0 = false, 1 = true.
	 */
	TMap<TWeakObjectPtr<AFGBuildable>, TArray<int8>> mLastConditionValues;

	/** Recipe of each machine at the last check (for "Recipe changed"; not saved). */
	TMap<TWeakObjectPtr<AFGBuildable>, TWeakObjectPtr<UClass>> mLastRecipes;

	float mTimeSinceEvaluation = 0.f;
	float mTimeSinceBatteryMerge = 0.f;

	/** Train stations: their displays show our texts (every machine with a screen, every second). */
	void UpdateStationDisplays();
	float mTimeSinceDisplays = 0.f;
	TSet<TWeakObjectPtr<AActor>> mStationDisplays;

	/** The markers above automated machines (local, never saved; not on a dedicated server). */
	UPROPERTY(Transient)
	TObjectPtr<class AAMMarkers> mMarkers;
};
