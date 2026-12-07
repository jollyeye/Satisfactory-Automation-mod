#include "Automation/AMTypes.h"
#include "Automation/AMResearch.h"
#include "FGRecipe.h"
#include "ItemAmount.h"
#include "Resources/FGItemDescriptor.h"
#include "Buildables/FGBuildableManufacturer.h"
#include "Buildables/FGBuildableResourceExtractor.h"
#include "Buildables/FGBuildableStorage.h"
#include "Buildables/FGBuildableGeneratorFuel.h"
#include "Buildables/FGBuildableCircuitSwitch.h"
#include "Buildables/FGBuildablePriorityPowerSwitch.h"
#include "Buildables/FGBuildablePipelinePump.h"
#include "Buildables/FGBuildablePipeReservoir.h"
#include "Buildables/FGBuildableResourceSink.h"
#include "Buildables/FGBuildableRailroadSignal.h"
#include "Buildables/FGBuildableRailroadStation.h"
#include "Buildables/FGBuildableTrainPlatformCargo.h"
#include "Buildables/FGBuildableDockingStation.h"
#include "Buildables/FGBuildableDroneStation.h"
#include "Buildables/FGCentralStorageContainer.h"
#include "FGBuildablePowerBooster.h"
#include "Buildables/FGBuildableFrackingActivator.h"
#include "Buildables/FGBuildableFrackingExtractor.h"
#include "Buildables/FGBuildablePowerStorage.h"
#include "FGPipeConnectionComponent.h"
#include "FGPowerConnectionComponent.h"
#include "FGFactoryConnectionComponent.h"
#include "GameFramework/Actor.h"
#include "Resources/FGPowerShardDescriptor.h"
#include "Automation/AMModHooks.h"
#include "Buildables/FGBuildableMAM.h"
#include "Buildables/FGBuildableTradingPost.h"
#include "FGInventoryComponent.h"
#include "UObject/UObjectIterator.h"
#include "AutomatedMachinesModule.h"

namespace
{
	/**
	 * The building has an input port for belts (whether a belt is attached now or not). The HUB's
	 * built-in biomass burners have none: nothing can arrive on a belt there.
	 */
	bool AMTY_HasBeltInput(const UObject* Machine)
	{
		const AActor* Actor = Cast<AActor>(Machine);
		if (!Actor)
		{
			return false;
		}
		TInlineComponentArray<UFGFactoryConnectionComponent*> Connections(Actor);
		for (const UFGFactoryConnectionComponent* Connection : Connections)
		{
			if (Connection && Connection->GetDirection() == EFactoryConnectionDirection::FCD_INPUT)
			{
				return true;
			}
		}
		return false;
	}
}

namespace
{
	FText AMTY_Text(const TCHAR* Text)
	{
		return FText::FromString(Text);
	}
}

FString AMRules::NormalizeEventName(const FString& Name)
{
	return Name.Replace(TEXT("|"), TEXT(" ")).TrimStartAndEnd().ToUpper();
}

bool AMRules::ReactionUses(const FAMReactionRule& Rule, const FString& Event)
{
	return Rule.Event == Event || Rule.AndEvents.Contains(Event);
}

FString AMRules::GroupKey(const FAMReactionRule& Rule)
{
	FString Key = Rule.Event;
	for (const FString& Other : Rule.AndEvents)
	{
		Key += TEXT("|") + Other;
	}
	return Key;
}

void AMRules::SplitGroupKey(const FString& Key, FString& OutEvent, TArray<FString>& OutAndEvents)
{
	TArray<FString> Parts;
	Key.ParseIntoArray(Parts, TEXT("|"), false);
	OutEvent = Parts.Num() > 0 ? Parts[0] : FString();
	OutAndEvents.Reset();
	for (int32 Index = 1; Index < Parts.Num(); ++Index)
	{
		OutAndEvents.Add(Parts[Index]);
	}
}

FString AMRules::GroupLabel(const FString& Key)
{
	return Key.Replace(TEXT("|"), TEXT("  and  "));
}

FText AMRules::GetConditionText(EAMCondition Condition)
{
	switch (Condition)
	{
	case EAMCondition::OutputFull:        return AMTY_Text(TEXT("Output full"));
	case EAMCondition::OutputNotFull:     return AMTY_Text(TEXT("Output not full"));
	case EAMCondition::StartsProducing:   return AMTY_Text(TEXT("Starts producing"));
	case EAMCondition::StopsProducing:    return AMTY_Text(TEXT("Stops producing"));
	case EAMCondition::LosesPower:        return AMTY_Text(TEXT("Loses power"));
	case EAMCondition::GetsPower:         return AMTY_Text(TEXT("Gets power"));
	case EAMCondition::InputMissing:      return AMTY_Text(TEXT("Input missing"));
	case EAMCondition::InputAvailable:    return AMTY_Text(TEXT("Input available"));
	case EAMCondition::Paused:            return AMTY_Text(TEXT("Paused"));
	case EAMCondition::Resumed:           return AMTY_Text(TEXT("Resumed"));
	case EAMCondition::ProductivityBelow: return AMTY_Text(TEXT("Productivity below"));
	case EAMCondition::ProductivityAbove: return AMTY_Text(TEXT("Productivity above"));
	case EAMCondition::RecipeChanged:     return AMTY_Text(TEXT("Recipe changed"));
	case EAMCondition::InputFull:         return AMTY_Text(TEXT("Input full"));
	case EAMCondition::InputNotFull:      return AMTY_Text(TEXT("Input not full"));
	case EAMCondition::WrongInput:        return AMTY_Text(TEXT("Wrong input"));
	case EAMCondition::InputCorrect:      return AMTY_Text(TEXT("Input correct"));
	case EAMCondition::StorageFull:       return AMTY_Text(TEXT("Full"));
	case EAMCondition::StorageNotFull:    return AMTY_Text(TEXT("Not full"));
	case EAMCondition::StorageEmpty:      return AMTY_Text(TEXT("Empty"));
	case EAMCondition::StorageNotEmpty:   return AMTY_Text(TEXT("Not empty"));
	case EAMCondition::FillAbove:         return AMTY_Text(TEXT("Filled above"));
	case EAMCondition::FillBelow:         return AMTY_Text(TEXT("Filled below"));
	case EAMCondition::ItemCountAbove:    return AMTY_Text(TEXT("Item count above"));
	case EAMCondition::ItemCountBelow:    return AMTY_Text(TEXT("Item count below"));
	case EAMCondition::FuelEmpty:         return AMTY_Text(TEXT("Out of fuel"));
	case EAMCondition::FuelAvailable:     return AMTY_Text(TEXT("Has fuel"));
	case EAMCondition::FuelBelow:         return AMTY_Text(TEXT("Fuel below"));
	case EAMCondition::LoadAbove:         return AMTY_Text(TEXT("Load above"));
	case EAMCondition::LoadBelow:         return AMTY_Text(TEXT("Load below"));
	case EAMCondition::FuseBlown:         return AMTY_Text(TEXT("Fuse blown"));
	case EAMCondition::FuseReset:         return AMTY_Text(TEXT("Fuse reset"));
	case EAMCondition::MilestoneCompleted: return AMTY_Text(TEXT("Milestone completed"));
	case EAMCondition::ResearchCompleted: return AMTY_Text(TEXT("Research completed"));
	case EAMCondition::SwitchedOn:        return AMTY_Text(TEXT("Switched on"));
	case EAMCondition::SwitchedOff:       return AMTY_Text(TEXT("Switched off"));
	case EAMCondition::GridAUsesMore:     return AMTY_Text(TEXT("A usage > B usage"));
	case EAMCondition::GridBUsesMore:     return AMTY_Text(TEXT("A usage < B usage"));
	case EAMCondition::GridAMakesMore:    return AMTY_Text(TEXT("A power > B power"));
	case EAMCondition::GridBMakesMore:    return AMTY_Text(TEXT("A power < B power"));
	case EAMCondition::FlowAbove:         return AMTY_Text(TEXT("Flow above"));
	case EAMCondition::FlowBelow:         return AMTY_Text(TEXT("Flow below"));
	case EAMCondition::CouponsAbove:      return AMTY_Text(TEXT("Coupons above"));
	case EAMCondition::CouponsBelow:      return AMTY_Text(TEXT("Coupons below"));
	case EAMCondition::SignalRed:         return AMTY_Text(TEXT("Turns red"));
	case EAMCondition::SignalGreen:       return AMTY_Text(TEXT("Turns green"));
	case EAMCondition::TrainInBlock:      return AMTY_Text(TEXT("Train on track"));
	case EAMCondition::BlockEmpty:        return AMTY_Text(TEXT("Track empty"));
	case EAMCondition::TrainArrives:      return AMTY_Text(TEXT("Train arrives"));
	case EAMCondition::TrainLeaves:       return AMTY_Text(TEXT("Train leaves"));
	case EAMCondition::TransferDone:      return AMTY_Text(TEXT("Docking done"));
	case EAMCondition::PlatformBusy:      return AMTY_Text(TEXT("Busy"));
	case EAMCondition::PlatformIdle:      return AMTY_Text(TEXT("Not busy"));
	case EAMCondition::VehicleArrives:    return AMTY_Text(TEXT("Vehicle arrives"));
	case EAMCondition::VehicleLeaves:     return AMTY_Text(TEXT("Vehicle leaves"));
	case EAMCondition::TransferAbove:     return AMTY_Text(TEXT("Transfer rate above"));
	case EAMCondition::TransferBelow:     return AMTY_Text(TEXT("Transfer rate below"));
	case EAMCondition::MaxTransferAbove:  return AMTY_Text(TEXT("Max transfer above"));
	case EAMCondition::MaxTransferBelow:  return AMTY_Text(TEXT("Max transfer below"));
	case EAMCondition::BatteryAbove:      return AMTY_Text(TEXT("Charge above"));
	case EAMCondition::BatteryBelow:      return AMTY_Text(TEXT("Charge below"));
	case EAMCondition::BatteryFull:       return AMTY_Text(TEXT("Batteries full"));
	case EAMCondition::BatteryEmpty:      return AMTY_Text(TEXT("Batteries empty"));
	case EAMCondition::BatteryCharging:   return AMTY_Text(TEXT("Charging"));
	case EAMCondition::BatteryDischarging: return AMTY_Text(TEXT("Discharging"));
	case EAMCondition::BatteryEmptiesWithin: return AMTY_Text(TEXT("Empties within"));
	case EAMCondition::OutgoingCountAbove: return AMTY_Text(TEXT("Outgoing items above"));
	case EAMCondition::OutgoingCountBelow: return AMTY_Text(TEXT("Outgoing items below"));
	case EAMCondition::IncomingCountAbove: return AMTY_Text(TEXT("Incoming items above"));
	case EAMCondition::IncomingCountBelow: return AMTY_Text(TEXT("Incoming items below"));
	case EAMCondition::OutgoingRateAbove:  return AMTY_Text(TEXT("Outgoing rate above"));
	case EAMCondition::OutgoingRateBelow:  return AMTY_Text(TEXT("Outgoing rate below"));
	case EAMCondition::IncomingRateAbove:  return AMTY_Text(TEXT("Incoming rate above"));
	case EAMCondition::IncomingRateBelow:  return AMTY_Text(TEXT("Incoming rate below"));
	case EAMCondition::DepotCountAbove:    return AMTY_Text(TEXT("Depot items above"));
	case EAMCondition::DepotCountBelow:    return AMTY_Text(TEXT("Depot items below"));
	default:                              return FText::GetEmpty();
	}
}

FText AMRules::GetActionText(EAMAction Action)
{
	switch (Action)
	{
	case EAMAction::Pause:         return AMTY_Text(TEXT("Pause"));
	case EAMAction::Resume:        return AMTY_Text(TEXT("Resume"));
	case EAMAction::TogglePause:   return AMTY_Text(TEXT("Pause or resume"));
	case EAMAction::SetClockSpeed: return AMTY_Text(TEXT("Set clock speed"));
	case EAMAction::DeleteOutput:  return AMTY_Text(TEXT("Delete output"));
	case EAMAction::DeleteInput:   return AMTY_Text(TEXT("Delete input"));
	case EAMAction::ChangeRecipe:  return AMTY_Text(TEXT("Change recipe"));
	case EAMAction::ShowMessage:   return AMTY_Text(TEXT("Show message"));
	case EAMAction::PlaySound:     return AMTY_Text(TEXT("Play sound"));
	case EAMAction::DeleteContents: return AMTY_Text(TEXT("Delete contents"));
	case EAMAction::SwitchOn:      return AMTY_Text(TEXT("Turn on"));
	case EAMAction::SwitchOff:     return AMTY_Text(TEXT("Turn off"));
	case EAMAction::ToggleSwitch:  return AMTY_Text(TEXT("Turn on or off"));
	case EAMAction::SetPriority:   return AMTY_Text(TEXT("Set priority"));
	case EAMAction::SetFlowLimit:  return AMTY_Text(TEXT("Set flow limit"));
	case EAMAction::FlushNetwork:  return AMTY_Text(TEXT("Flush pipe network"));
	case EAMAction::FlushBuffer:   return AMTY_Text(TEXT("Flush buffer"));
	case EAMAction::BlockSignal:   return AMTY_Text(TEXT("Block"));
	case EAMAction::UnblockSignal: return AMTY_Text(TEXT("Unblock"));
	case EAMAction::StationText:   return AMTY_Text(TEXT("Display text"));
	case EAMAction::StationName:   return AMTY_Text(TEXT("Display its name"));
	case EAMAction::LoadMode:      return AMTY_Text(TEXT("Load mode"));
	case EAMAction::UnloadMode:    return AMTY_Text(TEXT("Unload mode"));
	case EAMAction::OverflowOn:    return AMTY_Text(TEXT("Output overflow on"));
	case EAMAction::OverflowOff:   return AMTY_Text(TEXT("Output overflow off"));
	case EAMAction::ReplaceFuelOn: return AMTY_Text(TEXT("Replace differing fuel on"));
	case EAMAction::ReplaceFuelOff: return AMTY_Text(TEXT("Replace differing fuel off"));
	case EAMAction::DeleteOutgoing: return AMTY_Text(TEXT("Delete outgoing items"));
	case EAMAction::DeleteIncoming: return AMTY_Text(TEXT("Delete incoming items"));
	case EAMAction::SetAmplification: return AMTY_Text(TEXT("Somersloop amplification"));
	case EAMAction::PointToTrigger: return AMTY_Text(TEXT("Point to the machine"));
	case EAMAction::PointToThis:    return AMTY_Text(TEXT("Point to this machine"));
	case EAMAction::HoldVehicles:   return AMTY_Text(TEXT("Hold vehicles here"));
	case EAMAction::ReleaseVehicles: return AMTY_Text(TEXT("Release vehicles"));
	default:                       return FText::GetEmpty();
	}
}

FText AMRules::GetConditionDescription(EAMCondition Condition)
{
	switch (Condition)
	{
	case EAMCondition::OutputFull:
		return AMTY_Text(TEXT("Triggers when the output slot fills up: there is no room for the next batch, so the machine is about to stop.\n\nUse it to pause the machines that feed this one, so they stop wasting power and resources."));
	case EAMCondition::OutputNotFull:
		return AMTY_Text(TEXT("Triggers when the output slot has room again, for example after a belt or a player took items out.\n\nPair it with Output full to resume the machines you paused."));
	case EAMCondition::StartsProducing:
		return AMTY_Text(TEXT("Triggers when the machine starts making items: after it was paused, had no power, no input or a full output."));
	case EAMCondition::StopsProducing:
		return AMTY_Text(TEXT("Triggers when the machine stops making items, for any reason: no input, full output, no power, or paused."));
	case EAMCondition::LosesPower:
		return AMTY_Text(TEXT("Triggers when the machine has no power any more: its power circuit is down (a fuse blew, the generators stopped) or it was disconnected."));
	case EAMCondition::GetsPower:
		return AMTY_Text(TEXT("Triggers when the machine has power again, e.g. after you reset a blown fuse or connected it."));
	case EAMCondition::InputMissing:
		return AMTY_Text(TEXT("Triggers when the input slots do not have enough of an ingredient for the next batch, so the machine has to wait.\n\nUse it to start the machines that supply this one."));
	case EAMCondition::InputAvailable:
		return AMTY_Text(TEXT("Triggers when the input slots have every ingredient for the next batch again."));
	case EAMCondition::Paused:
		return AMTY_Text(TEXT("Triggers when the machine is put on standby: with its standby button, or by an action of an event."));
	case EAMCondition::Resumed:
		return AMTY_Text(TEXT("Triggers when the machine is taken off standby: with its standby button, or by an action of an event."));
	case EAMCondition::ProductivityBelow:
		return AMTY_Text(TEXT("Triggers when the productivity shown in the machine's window drops below the percentage you set: the machine spent too much time waiting for input, for room in the output, or for power."));
	case EAMCondition::ProductivityAbove:
		return AMTY_Text(TEXT("Triggers when the productivity shown in the machine's window rises above the percentage you set."));
	case EAMCondition::RecipeChanged:
		return AMTY_Text(TEXT("Triggers when someone picks another recipe for this machine (also when an action changes it)."));
	case EAMCondition::InputFull:
		return AMTY_Text(TEXT("Triggers when an input slot is full and cannot take more of its ingredient: more arrives than the machine uses, so the belt or pipe feeding it backs up.\n\nUse it to slow down or pause the machines that supply this one."));
	case EAMCondition::InputNotFull:
		return AMTY_Text(TEXT("Triggers when every input slot has room again for more of its ingredient."));
	case EAMCondition::WrongInput:
		return AMTY_Text(TEXT("Triggers when a belt or pipe brings something that is not an ingredient of the recipe. The machine refuses it, so the belt stops behind it.\n\nUse it to get a message, or switch on \"Pass wrong items through\" in Options."));
	case EAMCondition::InputCorrect:
		return AMTY_Text(TEXT("Triggers when no belt or pipe brings a wrong item any more."));
	case EAMCondition::StorageFull:
		return AMTY_Text(TEXT("Triggers when the container cannot take what a belt brings, so the belt stops: every slot holds a full stack, or the item's stacks are full and no slot is empty for it (in a container with several kinds of items).\n\nUse it to pause the machines that fill it."));
	case EAMCondition::StorageNotFull:
		return AMTY_Text(TEXT("Triggers when the container can take what its belts bring again."));
	case EAMCondition::StorageEmpty:
		return AMTY_Text(TEXT("Triggers when the last item has left the container.\n\nUse it to start the machines that fill it."));
	case EAMCondition::StorageNotEmpty:
		return AMTY_Text(TEXT("Triggers when the first item arrives in an empty container."));
	case EAMCondition::FillAbove:
		return AMTY_Text(TEXT("Triggers when the container is filled above the percentage you set. 100% is every slot holding a full stack; a slot with half a stack counts as half a slot.\n\nUse it to slow down or pause the machines that fill it before it is completely full."));
	case EAMCondition::FillBelow:
		return AMTY_Text(TEXT("Triggers when the container is filled below the percentage you set (counted like Filled above).\n\nUse it to start the machines that fill it again before it runs empty."));
	case EAMCondition::ItemCountAbove:
		return AMTY_Text(TEXT("Triggers when the container holds more of one item than the number you set. Pick the item under the event.\n\nMade for containers with several kinds of items: e.g. pause the Constructor making Iron Plates when there are more than 500."));
	case EAMCondition::ItemCountBelow:
		return AMTY_Text(TEXT("Triggers when the container holds less of one item than the number you set. Pick the item under the event.\n\nE.g. resume the Constructor making Iron Plates when there are fewer than 200."));
	case EAMCondition::FuelEmpty:
		return AMTY_Text(TEXT("Generator: triggers when it has burned its last fuel: no fuel in its slot and nothing burning, so it stops making power.\n\nTruck station: triggers when its fuel slot is empty, so it cannot refuel the vehicles that dock.\n\nUse it to get a message, or to start a backup."));
	case EAMCondition::FuelAvailable:
		return AMTY_Text(TEXT("Triggers when there is fuel again."));
	case EAMCondition::FuelBelow:
		return AMTY_Text(TEXT("Triggers when the fuel slot holds fewer items than the number you set: it is running low.\n\nUse it to start the machines that bring its fuel, or to get a warning before it runs out."));
	case EAMCondition::LoadAbove:
		return AMTY_Text(TEXT("Triggers when the generator's load rises above the percentage you set: how much of what it can make the power grid is using.\n\nUse it to start more generators before the grid runs out of power and the fuse blows."));
	case EAMCondition::LoadBelow:
		return AMTY_Text(TEXT("Triggers when the generator's load drops below the percentage you set: the grid needs less power.\n\nUse it to pause extra generators and save fuel."));
	case EAMCondition::FuseBlown:
		return AMTY_Text(TEXT("Triggers when the fuse of the generator's power grid blows: the machines used more power than the generators make, so the whole grid is off until someone resets the fuse."));
	case EAMCondition::FuseReset:
		return AMTY_Text(TEXT("Triggers when the fuse of the generator's power grid is reset and the grid is on again."));
	case EAMCondition::MilestoneCompleted:
		return AMTY_Text(TEXT("Triggers when a milestone is completed in the HUB (any milestone, by any player).\n\nUse it to show a message, play a sound, or start machines waiting for the next tier."));
	case EAMCondition::ResearchCompleted:
		return AMTY_Text(TEXT("Triggers when a MAM research is completed (any research, also hard drives): its results can be claimed.\n\nUse it to get a message or a sound while you are away from the MAM."));
	case EAMCondition::SwitchedOn:
		return AMTY_Text(TEXT("Triggers when the switch is turned on: by a player, or by an action of an event. The two power grids it joins are one again."));
	case EAMCondition::SwitchedOff:
		return AMTY_Text(TEXT("Triggers when the switch is turned off: by a player, by an action of an event, or (a priority switch) by the game during a power shortage.\n\nUse it to get a message when a priority switch cuts off part of the factory."));
	case EAMCondition::GridAUsesMore:
		return AMTY_Text(TEXT("Triggers when the machines of Power Grid A (the left graph in the switch's window) use more power than those of Power Grid B.\n\nPair it with \"A usage < B usage\", which triggers when it turns the other way."));
	case EAMCondition::GridBUsesMore:
		return AMTY_Text(TEXT("Triggers when the machines of Power Grid A use less power than those of Power Grid B (the right graph in the switch's window)."));
	case EAMCondition::GridAMakesMore:
		return AMTY_Text(TEXT("Triggers when the generators of Power Grid A can make more power than those of Power Grid B: their capacity (the top line of the graph), which counts only generators that have fuel.\n\nPair it with \"A power < B power\", which triggers when it turns the other way."));
	case EAMCondition::GridBMakesMore:
		return AMTY_Text(TEXT("Triggers when the generators of Power Grid A can make less power than those of Power Grid B (their capacity, generators with fuel only)."));
	case EAMCondition::TrainArrives:
		return AMTY_Text(TEXT("Triggers when a train docks at the station."));
	case EAMCondition::TrainLeaves:
		return AMTY_Text(TEXT("Triggers when the docked train leaves the station."));
	case EAMCondition::TransferDone:
		return AMTY_Text(TEXT("Triggers when the docked train has finished its docking: the freight platforms next to the station have finished loading / unloading it."));
	case EAMCondition::PlatformBusy:
		return AMTY_Text(TEXT("Triggers when the platform or truck station starts loading or unloading a docked train or vehicle."));
	case EAMCondition::PlatformIdle:
		return AMTY_Text(TEXT("Triggers when the platform or truck station has nothing to do: nothing docked, or its loading / unloading is finished."));
	case EAMCondition::VehicleArrives:
		return AMTY_Text(TEXT("Triggers when a vehicle (truck, tractor, explorer) docks at the truck station."));
	case EAMCondition::VehicleLeaves:
		return AMTY_Text(TEXT("Triggers when the docked vehicle leaves the truck station."));
	case EAMCondition::TransferAbove:
		return AMTY_Text(TEXT("Triggers when the station's transfer rate (items per minute, as in its window: what the vehicles docking here move on average) rises above the number you set."));
	case EAMCondition::TransferBelow:
		return AMTY_Text(TEXT("Triggers when the station's transfer rate (items per minute) drops below the number you set.\n\nUse it to hear about a route that slows down or stops."));
	case EAMCondition::MaxTransferAbove:
		return AMTY_Text(TEXT("Triggers when the station's maximum transfer rate (stacks per minute, as in its window: the most the vehicles docking here could move) rises above the number you set."));
	case EAMCondition::MaxTransferBelow:
		return AMTY_Text(TEXT("Triggers when the station's maximum transfer rate (stacks per minute) drops below the number you set."));
	case EAMCondition::BatteryAbove:
		return AMTY_Text(TEXT("Triggers when the batteries of this power grid, all together, hold more than this percent of their capacity.\n\nThe event list of a Power Storage is the same for every Power Storage on the grid, and each event is triggered once for the whole grid."));
	case EAMCondition::BatteryBelow:
		return AMTY_Text(TEXT("Triggers when the batteries of this power grid, all together, hold less than this percent of their capacity.\n\nUse it to start backup generators before the batteries run out."));
	case EAMCondition::BatteryFull:
		return AMTY_Text(TEXT("Triggers when every battery of the grid is full."));
	case EAMCondition::BatteryEmpty:
		return AMTY_Text(TEXT("Triggers when every battery of the grid is empty."));
	case EAMCondition::BatteryCharging:
		return AMTY_Text(TEXT("Triggers when the batteries of the grid are charging: the grid makes more power than it uses and the extra goes into them."));
	case EAMCondition::BatteryDischarging:
		return AMTY_Text(TEXT("Triggers when the batteries of the grid are discharging: the grid uses more power than it makes and they cover the rest."));
	case EAMCondition::BatteryEmptiesWithin:
		return AMTY_Text(TEXT("Triggers when the batteries are discharging and, at this rate, will be empty in less than this many minutes (the time the game's own battery display shows).\n\nUse it for a warning that still leaves time to act."));
	case EAMCondition::OutgoingCountAbove:
		return AMTY_Text(TEXT("Triggers when the outgoing buffer (the items waiting for a drone to carry them away) holds more of one item than the number you set. Pick the item under the event."));
	case EAMCondition::OutgoingCountBelow:
		return AMTY_Text(TEXT("Triggers when the outgoing buffer holds less of one item than the number you set. Pick the item under the event."));
	case EAMCondition::IncomingCountAbove:
		return AMTY_Text(TEXT("Triggers when the incoming buffer (the items the drones brought) holds more of one item than the number you set. Pick the item under the event."));
	case EAMCondition::IncomingCountBelow:
		return AMTY_Text(TEXT("Triggers when the incoming buffer holds less of one item than the number you set. Pick the item under the event."));
	case EAMCondition::OutgoingRateAbove:
		return AMTY_Text(TEXT("Triggers when the items this port sends away per minute (average of the drones' trips, as the game's own statistics show) are above the number you set."));
	case EAMCondition::OutgoingRateBelow:
		return AMTY_Text(TEXT("Triggers when the items this port sends away per minute are below the number you set."));
	case EAMCondition::IncomingRateAbove:
		return AMTY_Text(TEXT("Triggers when the items this port receives per minute (average of the drones' trips) are above the number you set."));
	case EAMCondition::IncomingRateBelow:
		return AMTY_Text(TEXT("Triggers when the items this port receives per minute are below the number you set."));
	case EAMCondition::DepotCountAbove:
		return AMTY_Text(TEXT("Triggers when the Dimensional Depot (the storage every uplink fills, shared by the whole factory) holds more of one item than the number you set. Pick the item under the event."));
	case EAMCondition::DepotCountBelow:
		return AMTY_Text(TEXT("Triggers when the Dimensional Depot holds less of one item than the number you set. Pick the item under the event.\n\nUse it to start the production that feeds the uplinks again."));
	case EAMCondition::SignalRed:
		return AMTY_Text(TEXT("Triggers when the signal turns red: trains must stop at it (its block is taken, or it is blocked)."));
	case EAMCondition::SignalGreen:
		return AMTY_Text(TEXT("Triggers when the signal turns green: trains may pass."));
	case EAMCondition::TrainInBlock:
		return AMTY_Text(TEXT("Triggers when a train enters the track this signal guards (after it, up to the next signals)."));
	case EAMCondition::BlockEmpty:
		return AMTY_Text(TEXT("Triggers when the last train leaves the track this signal guards."));
	case EAMCondition::CouponsAbove:
		return AMTY_Text(TEXT("Triggers when there are more coupons than this to print (the coupons the AWESOME Sinks have earned and nobody has printed yet; the same number at every sink).\n\nUse it to get a message when it is time to go shopping."));
	case EAMCondition::CouponsBelow:
		return AMTY_Text(TEXT("Triggers when there are fewer coupons than this to print (for example after printing them)."));
	case EAMCondition::FlowAbove:
		return AMTY_Text(TEXT("Triggers when more fluid than this flows through it (m3 per minute, like its window's flow)."));
	case EAMCondition::FlowBelow:
		return AMTY_Text(TEXT("Triggers when less fluid than this flows through it (m3 per minute). 0: triggers when nothing flows any more."));
	default:
		return FText::GetEmpty();
	}
}

FText AMRules::GetActionDescription(EAMAction Action)
{
	switch (Action)
	{
	case EAMAction::Pause:
		return AMTY_Text(TEXT("Puts the machine on standby, like its own standby button: it makes nothing and uses no power until it is resumed."));
	case EAMAction::Resume:
		return AMTY_Text(TEXT("Takes the machine off standby, so it works again. Does nothing if it is already running."));
	case EAMAction::TogglePause:
		return AMTY_Text(TEXT("Switches standby: a running machine is paused, a paused machine is resumed. Handy for one event that turns something on and off."));
	case EAMAction::PointToTrigger:
		return AMTY_Text(TEXT("Shows every player the machine that triggered the event, on the compass and the map, with a ring pulsing on it, like Locate in the Events Overview. It goes when the player gets close, or as the resource scanner's marks do. Its icon: the machine's, or one of the game's sign icons (warning, power, droplet...).\n\nWith \"and\": the machine whose event just completed it. Events the world triggers (milestone, research) point nowhere."));
	case EAMAction::PointToThis:
		return AMTY_Text(TEXT("Shows every player this machine on the compass and the map, with a ring pulsing on it, like Locate in the Events Overview. It goes when the player gets close, or as the resource scanner's marks do. Its icon: the machine's, or one of the game's sign icons (warning, power, droplet...)."));
	case EAMAction::SetAmplification:
		return AMTY_Text(TEXT("Sets how much the Somersloops in the machine amplify its production: 1x is none (normal output and power), 2x is double output from the same input, for much more power. The levels follow its Somersloop slots (one slot: 1x or 2x; four: 1x, 1.25x, 1.5x, 1.75x, 2x).\n\nOnly the Somersloops you placed in the machine count: with fewer than a level needs, it amplifies as far as they allow. Like the game, the change applies from the next item it makes."));
	case EAMAction::SetClockSpeed:
		return AMTY_Text(TEXT("Sets the machine's clock speed to the percentage you choose, like the clock speed slider in its window. Above 100% needs Power Shards in the machine; the speed is limited to what its shards allow."));
	case EAMAction::DeleteOutput:
		return AMTY_Text(TEXT("Destroys everything in the machine's output slots. The items are gone for good: no points, no refund.\n\nWith \"Output full\" on the same machine, it never stops for a full output: what nobody takes away is thrown away."));
	case EAMAction::DeleteInput:
		return AMTY_Text(TEXT("Destroys everything in the machine's input slots, including fluids. The items are gone for good: no points, no refund.\n\nHandy to clear out leftovers, e.g. after the recipe was changed."));
	case EAMAction::ShowMessage:
		return AMTY_Text(TEXT("Shows a message on the screen of every player, in the game's notifications.\n\nIt shows the event's name with your text under it; leave the text empty to show which machine rang it, e.g. \"PLATES BACKED UP - Triggered by Constructor\"."));
	case EAMAction::PlaySound:
		return AMTY_Text(TEXT("Plays a short sound for every player, wherever they are. Choose one of a few sounds of the game; picking one in the list plays it once so you can hear it."));
	case EAMAction::DeleteOutgoing:
		return AMTY_Text(TEXT("Destroys everything in the outgoing buffer: the items waiting for a drone to carry them away. They are gone for good: no points, no refund.\n\nWith \"Outgoing items above\" it works as an overflow for a port that sends more than the drones carry."));
	case EAMAction::DeleteIncoming:
		return AMTY_Text(TEXT("Destroys everything in the incoming buffer: the items the drones brought. They are gone for good: no points, no refund.\n\nWith \"Output full\" on the same port it keeps the port from blocking when nothing takes the items."));
	case EAMAction::DeleteContents:
		return AMTY_Text(TEXT("Destroys everything in the container that a player could throw in the trash (the rest stays). The items are gone for good: no points, no refund.\n\nWith \"Full\" or \"Filled above\" on the same container, it works as an overflow that throws away what nobody uses."));
	case EAMAction::ChangeRecipe:
		return AMTY_Text(TEXT("Switches the machine to the recipe you choose.\n\nThe game only allows this with empty slots, so everything in the input and output slots is destroyed first (no refund). Does nothing if the machine already makes this recipe."));
	case EAMAction::SwitchOn:
		return AMTY_Text(TEXT("Turns the switch on, like its own button: the power grids on its two sides are joined. Does nothing if it is already on."));
	case EAMAction::SwitchOff:
		return AMTY_Text(TEXT("Turns the switch off, like its own button: the power grid behind it is cut off. Does nothing if it is already off."));
	case EAMAction::ToggleSwitch:
		return AMTY_Text(TEXT("Turns the switch off if it is on, on if it is off. Handy for one event that switches something on and off."));
	case EAMAction::SetFlowLimit:
		return AMTY_Text(TEXT("Sets the flow limit, like the slider in its window (m3 per minute). 0 closes it: nothing flows through."));
	case EAMAction::FlushNetwork:
		return AMTY_Text(TEXT("Empties the pipe network, like the Flush button of a pipe: all the fluid in it is destroyed and the network forgets its fluid.\n\nValves and buffers do not split a network: this empties every pipe, pump, valve and buffer connected to it."));
	case EAMAction::ReplaceFuelOn:
		return AMTY_Text(TEXT("On: the truck station's \"Replace Differing Fuel\" switch is turned on when the event is triggered: a docked vehicle burning another fuel gets it swapped for the station's fuel."));
	case EAMAction::ReplaceFuelOff:
		return AMTY_Text(TEXT("Off: the truck station's \"Replace Differing Fuel\" switch is turned off when the event is triggered: vehicles keep their own fuel."));
	case EAMAction::OverflowOn:
		return AMTY_Text(TEXT("On: the machine's Output overflow option is switched on when the event is triggered: everything that would block an input belt goes onto the output belt."));
	case EAMAction::OverflowOff:
		return AMTY_Text(TEXT("Off: the machine's Output overflow option is switched off when the event is triggered: blocking items stay on the input belt."));
	case EAMAction::LoadMode:
		return AMTY_Text(TEXT("On: the platform loads its contents into docked trains. Off: it unloads them into the platform (like the Load / Unload switch in its window)."));
	case EAMAction::UnloadMode:
		return AMTY_Text(TEXT("Off: the platform unloads docked trains into itself."));
	case EAMAction::StationText:
		return AMTY_Text(TEXT("The display on the station or power switch shows this text instead of its name. Empty: it shows its name again.\n\nOnly the display changes: the station or switch keeps its name (map, timetables, the switch's window)."));
	case EAMAction::StationName:
		return AMTY_Text(TEXT("The station shows its own name again."));
	case EAMAction::BlockSignal:
		return AMTY_Text(TEXT("On: the signal stays red when the event is triggered: trains arriving at it wait, until an event unblocks it (off). A train already past the signal is not stopped."));
	case EAMAction::UnblockSignal:
		return AMTY_Text(TEXT("Off: the signal works normally again when the event is triggered."));
	case EAMAction::FlushBuffer:
		return AMTY_Text(TEXT("Empties this fluid buffer only, like its own Flush button: its fluid is destroyed. The pipes around it keep theirs."));
	case EAMAction::HoldVehicles:
		return AMTY_Text(TEXT("On: a vehicle that reaches this station's parking spot stops there, before loading or unloading: its autopilot is switched off, as you can do in the vehicle's window. Off: the vehicles parked there get their autopilot back, dock as usual and go on with their route.\n\nVehicles behind a held one wait for the docking spot. Uninstalling the mod: a held vehicle keeps its autopilot off, switch it on in its window."));
	case EAMAction::ReleaseVehicles:
		return AMTY_Text(TEXT("Off: the vehicles this station held get their autopilot back and go on with their route."));
	case EAMAction::SetPriority:
		return AMTY_Text(TEXT("Sets the priority of the switch, like the priority in its window. During a power shortage the game turns off the switches with the highest number first; 0 means the game never turns this one off."));
	default:
		return FText::GetEmpty();
	}
}

AMRules::FValueInfo AMRules::GetConditionValueInfo(EAMCondition Condition)
{
	FValueInfo Info;
	if (Condition == EAMCondition::ModCondition)
	{
		// A number for another mod's condition (shown only if its function takes one).
		Info.bNeeded = true;
		Info.Label = TEXT("Value");
		Info.Min = -1000000000.f;
		Info.Max = 1000000000.f;
		Info.Unit = TEXT("");
		return Info;
	}
	if (Condition == EAMCondition::ProductivityBelow || Condition == EAMCondition::ProductivityAbove)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Productivity");
		Info.Min = 0.f;
		Info.Max = 100.f;
		Info.Default = 50.f;
	}
	else if (Condition == EAMCondition::FillAbove || Condition == EAMCondition::FillBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Filled");
		Info.Min = 0.f;
		Info.Max = 100.f;
		Info.Default = Condition == EAMCondition::FillAbove ? 90.f : 10.f;
	}
	else if (Condition == EAMCondition::LoadAbove || Condition == EAMCondition::LoadBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Load");
		Info.Min = 0.f;
		Info.Max = 100.f;
		Info.Default = Condition == EAMCondition::LoadAbove ? 90.f : 20.f;
	}
	else if (Condition == EAMCondition::BatteryAbove || Condition == EAMCondition::BatteryBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Charge");
		Info.Min = 0.f;
		Info.Max = 100.f;
		Info.Default = Condition == EAMCondition::BatteryAbove ? 90.f : 20.f;
		Info.Unit = TEXT("%");
	}
	else if (Condition == EAMCondition::BatteryEmptiesWithin)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Minutes");
		Info.Min = 0.f;
		Info.Max = 9999.f;
		Info.Default = 10.f;
		Info.Unit = TEXT("min");
	}
	else if (Condition == EAMCondition::TransferAbove || Condition == EAMCondition::TransferBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Rate");
		Info.Min = 0.f;
		Info.Max = 99999.f;
		Info.Default = Condition == EAMCondition::TransferAbove ? 100.f : 10.f;
		Info.Unit = TEXT("/min");
	}
	else if (Condition == EAMCondition::MaxTransferAbove || Condition == EAMCondition::MaxTransferBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Max");
		Info.Min = 0.f;
		Info.Max = 9999.f;
		Info.Default = Condition == EAMCondition::MaxTransferAbove ? 10.f : 1.f;
		Info.Unit = TEXT("stacks/min");
	}
	else if (Condition == EAMCondition::FlowAbove || Condition == EAMCondition::FlowBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Flow");
		Info.Min = 0.f;
		Info.Max = 600.f;
		Info.Default = Condition == EAMCondition::FlowAbove ? 300.f : 1.f;
		Info.Unit = TEXT("m3/min");
	}
	else if (Condition == EAMCondition::CouponsAbove || Condition == EAMCondition::CouponsBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Coupons");
		Info.Min = 0.f;
		Info.Max = 999999.f;
		Info.Default = Condition == EAMCondition::CouponsAbove ? 10.f : 1.f;
		Info.Unit = TEXT("");
	}
	else if (Condition == EAMCondition::FuelBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("#");
		Info.Min = 0.f;
		Info.Max = 999999.f;
		Info.Default = 20.f;
		Info.Unit = TEXT("");
	}
	else if (Condition >= EAMCondition::OutgoingRateAbove && Condition <= EAMCondition::IncomingRateBelow)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Rate");
		Info.Min = 0.f;
		Info.Max = 99999.f;
		Info.Default = (Condition == EAMCondition::OutgoingRateAbove || Condition == EAMCondition::IncomingRateAbove) ? 100.f : 10.f;
		Info.Unit = TEXT("/min");
	}
	else if (ConditionNeedsItem(Condition))
	{
		Info.bNeeded = true;
		Info.Label = TEXT("#");
		Info.Min = 0.f;
		Info.Max = 999999.f;
		Info.Default = (Condition == EAMCondition::ItemCountAbove || Condition == EAMCondition::OutgoingCountAbove || Condition == EAMCondition::IncomingCountAbove
			|| Condition == EAMCondition::DepotCountAbove) ? 500.f : 200.f;
		Info.Unit = TEXT("");
	}
	return Info;
}

AMRules::FValueInfo AMRules::GetActionValueInfo(EAMAction Action)
{
	FValueInfo Info;
	if (Action == EAMAction::SetClockSpeed)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Clock speed");
		Info.Min = 1.f;
		Info.Max = 250.f;
		Info.Default = 100.f;
	}
	else if (IsModAction(Action))
	{
		// A number for another mod's action (shown only if its function takes one).
		Info.bNeeded = true;
		Info.Label = TEXT("Value");
		Info.Min = -1000000000.f;
		Info.Max = 1000000000.f;
		Info.Default = 0.f;
		Info.Unit = TEXT("");
	}
	else if (Action == EAMAction::SetAmplification)
	{
		// Picked in a dropdown (not a number field); a new action starts at full amplification.
		Info.Default = 2.f;
	}
	else if (Action == EAMAction::SetFlowLimit)
	{
		Info.bNeeded = true;
		Info.Label = TEXT("Flow limit");
		Info.Min = 0.f;
		Info.Max = 600.f;
		Info.Default = 300.f;
		Info.Unit = TEXT("m3/min");
	}
	else if (Action == EAMAction::SetPriority)
	{
		// The game's priorities: 1 to 8, 0 = never turned off by the game.
		Info.bNeeded = true;
		Info.Label = TEXT("Priority");
		Info.Min = 0.f;
		Info.Max = 8.f;
		Info.Default = 1.f;
		Info.Unit = TEXT("");
	}
	return Info;
}

bool AMRules::ActionNeedsRecipe(EAMAction Action)
{
	return Action == EAMAction::ChangeRecipe;
}

bool AMRules::ActionNeedsMessage(EAMAction Action)
{
	return Action == EAMAction::ShowMessage || Action == EAMAction::StationText;
}

bool AMRules::IsWorldAction(EAMAction Action)
{
	return Action == EAMAction::ShowMessage || Action == EAMAction::PlaySound || Action == EAMAction::PointToTrigger;
}

bool AMRules::IsWorldCondition(EAMCondition Condition)
{
	return Condition == EAMCondition::MilestoneCompleted || Condition == EAMCondition::ResearchCompleted;
}

bool AMRules::IsMamCondition(EAMCondition Condition)
{
	return Condition == EAMCondition::ResearchCompleted;
}

bool AMRules::IsSwitchCondition(EAMCondition Condition)
{
	return Condition == EAMCondition::SwitchedOn || Condition == EAMCondition::SwitchedOff
		|| (Condition >= EAMCondition::GridAUsesMore && Condition <= EAMCondition::GridBMakesMore);
}

bool AMRules::ActionsConflict(EAMAction A, EAMAction B)
{
	auto Family = [](EAMAction Action) -> int32
	{
		switch (Action)
		{
		case EAMAction::Pause:
		case EAMAction::Resume:
		case EAMAction::TogglePause:  return 1;
		case EAMAction::SwitchOn:
		case EAMAction::SwitchOff:
		case EAMAction::ToggleSwitch: return 2;
		case EAMAction::BlockSignal:
		case EAMAction::UnblockSignal: return 3;
		case EAMAction::StationText:
		case EAMAction::StationName:   return 4;
		case EAMAction::LoadMode:
		case EAMAction::UnloadMode:    return 5;
		case EAMAction::OverflowOn:
		case EAMAction::OverflowOff:   return 6;
		case EAMAction::ReplaceFuelOn:
		case EAMAction::ReplaceFuelOff: return 7;
		case EAMAction::HoldVehicles:
		case EAMAction::ReleaseVehicles: return 8;
		default:                      return 100 + static_cast<int32>(Action);
		}
	};
	if (IsModAction(A) || IsModAction(B))
	{
		// Several of another mod's actions can go together (one per function: checked with the rule).
		return false;
	}
	return Family(A) == Family(B);
}

bool AMRules::IsSignalCondition(EAMCondition Condition)
{
	return Condition == EAMCondition::SignalRed || Condition == EAMCondition::SignalGreen
		|| Condition == EAMCondition::TrainInBlock || Condition == EAMCondition::BlockEmpty;
}

bool AMRules::IsSignalAction(EAMAction Action)
{
	return Action == EAMAction::BlockSignal || Action == EAMAction::UnblockSignal;
}

bool AMRules::IsFluidTruckStation(const UObject* Machine)
{
	const AFGBuildableDockingStation* Station = Cast<AFGBuildableDockingStation>(Machine);
	return Station && Station->GetDockingStationResourceForm() != EResourceForm::RF_SOLID;
}

bool AMRules::IsFluidPlatform(const UObject* Machine)
{
	const AActor* Actor = Cast<AActor>(Machine);
	return Actor && Actor->IsA<AFGBuildableTrainPlatformCargo>() && Actor->FindComponentByClass<UFGPipeConnectionComponent>();
}

bool AMRules::IsValve(const UObject* Machine)
{
	const AActor* Actor = Cast<AActor>(Machine);
	return Actor && Actor->IsA<AFGBuildablePipelinePump>() && !Actor->FindComponentByClass<UFGPowerConnectionComponent>();
}

bool AMRules::IsSwitchAction(EAMAction Action)
{
	return Action == EAMAction::SwitchOn || Action == EAMAction::SwitchOff || Action == EAMAction::ToggleSwitch || Action == EAMAction::SetPriority;
}

bool AMRules::ActionNeedsSound(EAMAction Action)
{
	return Action == EAMAction::PlaySound;
}

bool AMRules::ActionNeedsAmplification(EAMAction Action)
{
	return Action == EAMAction::SetAmplification;
}

bool AMRules::IsSettingAction(EAMAction Action, const UObject* Machine, FName ModFunction)
{
	switch (Action)
	{
	case EAMAction::Pause:
	case EAMAction::Resume:
	case EAMAction::SetClockSpeed:
	case EAMAction::SwitchOn:
	case EAMAction::SwitchOff:
	case EAMAction::SetPriority:
	case EAMAction::SetFlowLimit:
	case EAMAction::BlockSignal:
	case EAMAction::UnblockSignal:
	case EAMAction::StationText:
	case EAMAction::StationName:
	case EAMAction::LoadMode:
	case EAMAction::UnloadMode:
	case EAMAction::OverflowOn:
	case EAMAction::OverflowOff:
	case EAMAction::ReplaceFuelOn:
	case EAMAction::ReplaceFuelOff:
	case EAMAction::SetAmplification:
	case EAMAction::HoldVehicles:
	case EAMAction::ReleaseVehicles:
		return true;
	case EAMAction::ModAction:
	case EAMAction::ModActionOff:
	{
		const AMModHooks::FHook* Hook = AMModHooks::FindHook(Machine, ModFunction);
		return Hook && Hook->Value != AMModHooks::EValue::None;
	}
	default:
		return false;
	}
}

bool AMRules::IsModAction(EAMAction Action)
{
	return Action == EAMAction::ModAction || Action == EAMAction::ModActionOff;
}

bool AMRules::IsModCondition(EAMCondition Condition)
{
	return Condition == EAMCondition::ModCondition;
}

FText AMRules::GetRuleConditionText(const FAMFireRule& Rule, const UObject* Machine)
{
	return IsModCondition(Rule.Condition) ? FText::FromString(AMModHooks::GetLabel(Machine, Rule.ModFunction)) : GetConditionText(Rule.Condition);
}

FText AMRules::GetRuleConditionDescription(const FAMFireRule& Rule, UObject* Machine)
{
	return IsModCondition(Rule.Condition) ? AMModHooks::GetInfo(Machine, Rule.ModFunction) : GetConditionDescription(Rule.Condition);
}

FText AMRules::GetRuleActionText(const FAMReactionRule& Rule, const UObject* Machine)
{
	return IsModAction(Rule.Action) ? FText::FromString(AMModHooks::GetLabel(Machine, Rule.ModFunction)) : GetActionText(Rule.Action);
}

FText AMRules::GetRuleActionDescription(const FAMReactionRule& Rule, UObject* Machine)
{
	return IsModAction(Rule.Action) ? AMModHooks::GetInfo(Machine, Rule.ModFunction) : GetActionDescription(Rule.Action);
}

namespace
{
	/** Reaches the game's protected slot lookup (an exported member of the factory class). */
	struct FAMFactorySlotAccess : public AFGBuildableFactory
	{
		static void GetSlots(const AFGBuildableFactory* Factory, EPowerShardType Type, TArray<int32>& OutSlots)
		{
			static_cast<const FAMFactorySlotAccess*>(Factory)->GetSlotsForPowerShardType(Type, OutSlots);
		}
	};

	/** The Somersloop item (its stack size bounds the slot sizes read below). */
	TSubclassOf<UFGItemDescriptor> AMTY_SomersloopClass()
	{
		static TWeakObjectPtr<UClass> Cached;
		if (!Cached.IsValid())
		{
			// Any loaded production boost shard (the Somersloop); its asset path as a fallback.
			for (TObjectIterator<UClass> It; It; ++It)
			{
				if (It->IsChildOf(UFGPowerShardDescriptor::StaticClass()) && !It->HasAnyClassFlags(CLASS_Abstract)
					&& UFGPowerShardDescriptor::GetPowerShardType(TSubclassOf<UFGPowerShardDescriptor>(*It)) == EPowerShardType::PST_ProductionBoost)
				{
					Cached = *It;
					break;
				}
			}
			if (!Cached.IsValid())
			{
				Cached = LoadClass<UFGItemDescriptor>(nullptr, TEXT("/Game/FactoryGame/Prototype/WAT/Desc_WAT1.Desc_WAT1_C"));
			}
			UE_LOG(LogAutomatedMachines, Log, TEXT("Somersloop item: %s"), Cached.IsValid() ? *Cached->GetName() : TEXT("not found"));
		}
		return Cached.Get();
	}
}

int32 AMRules::GetAmplificationSlots(const UObject* Machine)
{
	// The game's Somersloop slot is one inventory slot holding 1, 2 or 4 of them (its slot size):
	// the machine's levels are its steps (Constructor 1: 1x 2x; Assembler 2: 1x 1.5x 2x; ...).
	const AFGBuildableManufacturer* Factory = Cast<AFGBuildableManufacturer>(Machine);
	const UFGInventoryComponent* Inventory = Factory ? Factory->GetPotentialInventory() : nullptr;
	if (!Inventory || !Factory->CanChangeProductionBoost())
	{
		return 0;
	}
	TArray<int32> Slots;
	FAMFactorySlotAccess::GetSlots(Factory, EPowerShardType::PST_ProductionBoost, Slots);
	const TSubclassOf<UFGItemDescriptor> Somersloop = AMTY_SomersloopClass();
	int32 Total = 0;
	for (const int32 Slot : Slots)
	{
		if (Inventory->IsValidIndex(Slot))
		{
			Total += FMath::Max(1, Inventory->GetSlotSize(Slot, Somersloop));
		}
	}
	// The game's machines hold 1, 2 or 4; more means the slot size could not be read.
	return FMath::Clamp(Total, 0, 4);
}

float AMRules::GetAmplificationLevel(int32 Step, int32 Slots)
{
	return Slots > 0 ? 1.f + static_cast<float>(FMath::Clamp(Step, 0, Slots)) / Slots : 1.f;
}

int32 AMRules::GetAmplificationStep(float Multiplier, int32 Slots)
{
	return Slots > 0 ? FMath::Clamp(FMath::RoundToInt((Multiplier - 1.f) * Slots), 0, Slots) : 0;
}

bool AMRules::IsPointAction(EAMAction Action)
{
	return Action == EAMAction::PointToTrigger || Action == EAMAction::PointToThis;
}

AMRules::EPointIcon AMRules::GetPointIcon(float Value)
{
	return static_cast<EPointIcon>(FMath::Clamp(FMath::RoundToInt(Value), 0, static_cast<int32>(EPointIcon::Count) - 1));
}

FString AMRules::GetPointIconLabel(EPointIcon Icon)
{
	switch (Icon)
	{
	case EPointIcon::Droplet:      return TEXT("Droplet");
	case EPointIcon::Radiation:    return TEXT("Radiation");
	case EPointIcon::ThumbsUp:     return TEXT("Thumbs up");
	case EPointIcon::ThumbsDown:   return TEXT("Thumbs down");
	case EPointIcon::Stop:         return TEXT("Stop");
	case EPointIcon::StorageCrate: return TEXT("Storage crate");
	case EPointIcon::Power:        return TEXT("Power");
	case EPointIcon::Warning:      return TEXT("Warning");
	case EPointIcon::FicsitCheck:  return TEXT("FICSIT check");
	case EPointIcon::Recycle:      return TEXT("Recycle");
	case EPointIcon::Trash:        return TEXT("Trash");
	case EPointIcon::QuestionMark: return TEXT("Question mark");
	default:                       return TEXT("Machine icon");
	}
}

namespace
{
	/** Another mod's action taking an enum (its names as choices), or null. */
	const AMModHooks::FHook* AMTY_ChoiceHook(EAMAction Action, const UObject* Machine, FName ModFunction)
	{
		const AMModHooks::FHook* Hook = AMRules::IsModAction(Action) ? AMModHooks::FindHook(Machine, ModFunction) : nullptr;
		return Hook && Hook->Value == AMModHooks::EValue::Choice ? Hook : nullptr;
	}
}

bool AMRules::ActionHasChoices(EAMAction Action, const UObject* Machine, FName ModFunction)
{
	return ActionNeedsAmplification(Action) || IsPointAction(Action) || AMTY_ChoiceHook(Action, Machine, ModFunction);
}

int32 AMRules::GetActionChoiceCount(EAMAction Action, const UObject* Machine, FName ModFunction)
{
	if (const AMModHooks::FHook* Hook = AMTY_ChoiceHook(Action, Machine, ModFunction))
	{
		return Hook->Choices.Num();
	}
	if (ActionNeedsAmplification(Action))
	{
		return GetAmplificationSlots(Machine) + 1;
	}
	return IsPointAction(Action) ? static_cast<int32>(EPointIcon::Count) : 0;
}

FString AMRules::GetActionChoiceLabel(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction)
{
	if (const AMModHooks::FHook* Hook = AMTY_ChoiceHook(Action, Machine, ModFunction))
	{
		return Hook->Choices.IsValidIndex(Index) ? Hook->Choices[Index] : FString();
	}
	if (ActionNeedsAmplification(Action))
	{
		return GetAmplificationLabel(GetAmplificationLevel(Index, GetAmplificationSlots(Machine)));
	}
	return GetPointIconLabel(GetPointIcon(static_cast<float>(Index)));
}

FString AMRules::GetActionChoiceInfo(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction)
{
	if (const AMModHooks::FHook* Hook = AMTY_ChoiceHook(Action, Machine, ModFunction))
	{
		// The action's own explanation (AM_Info_), the same for each of its choices.
		return AMModHooks::GetInfo(const_cast<UObject*>(Machine), ModFunction).ToString();
	}
	if (ActionNeedsAmplification(Action))
	{
		const int32 Slots = GetAmplificationSlots(Machine);
		return Index == 0
			? FString(TEXT("No amplification: normal output and power. The Somersloops stay in the machine."))
			: FString::Printf(TEXT("Needs %d of its %d Somersloop slots filled. With fewer Somersloops placed it amplifies as far as they allow."), Index, Slots);
	}
	return GetPointIcon(static_cast<float>(Index)) == EPointIcon::Machine
		? FString(TEXT("The compass and the map show the machine's own icon."))
		: FString(TEXT("The compass and the map show this sign icon (the game's own), with the machine's name."));
}

int32 AMRules::GetActionChoiceIndex(EAMAction Action, float Value, const UObject* Machine, FName ModFunction)
{
	if (const AMModHooks::FHook* Hook = AMTY_ChoiceHook(Action, Machine, ModFunction))
	{
		return AMModHooks::GetChoiceIndex(*Hook, Value);
	}
	if (ActionNeedsAmplification(Action))
	{
		return GetAmplificationStep(Value, GetAmplificationSlots(Machine));
	}
	return static_cast<int32>(GetPointIcon(Value));
}

float AMRules::GetActionChoiceValue(EAMAction Action, int32 Index, const UObject* Machine, FName ModFunction)
{
	if (const AMModHooks::FHook* Hook = AMTY_ChoiceHook(Action, Machine, ModFunction))
	{
		// The enum's value (saved in the rule), not its place in the list.
		return Hook->ChoiceValues.IsValidIndex(Index) ? static_cast<float>(Hook->ChoiceValues[Index]) : 0.f;
	}
	if (ActionNeedsAmplification(Action))
	{
		return GetAmplificationLevel(Index, GetAmplificationSlots(Machine));
	}
	return static_cast<float>(GetPointIcon(static_cast<float>(Index)));
}

FString AMRules::GetAmplificationLabel(float Multiplier)
{
	// 1x, 1.25x, 1.5x, 2x
	FString Number = FString::Printf(TEXT("%.2f"), FMath::Max(1.f, Multiplier));
	while (Number.EndsWith(TEXT("0")))
	{
		Number.LeftChopInline(1);
	}
	if (Number.EndsWith(TEXT(".")))
	{
		Number.LeftChopInline(1);
	}
	return Number + TEXT("x");
}

const TArray<AMRules::FSound>& AMRules::GetSounds()
{
	// Chosen from the game's sound events by name (short, not looping: no matching Stop_ event).
	static const TArray<FSound> Sounds = {
		{ TEXT("Blip"), TEXT("/Game/WwiseAudio/Events/Interface/CodecMessage/Play_UI_CodexMessage_Blip.Play_UI_CodexMessage_Blip"),
			TEXT("A short blip, the sound of a new message arriving.") },
		{ TEXT("Ping"), TEXT("/Game/WwiseAudio/Events/Equipment/ResourcePing/Play_EQ_Resource_Ping_Fire.Play_EQ_Resource_Ping_Fire"),
			TEXT("The ping of the resource scanner.") },
		{ TEXT("Warning"), TEXT("/Game/WwiseAudio/Events/Character/Player/TakeDamage/Play_P_Suit_Damage_Warning.Play_P_Suit_Damage_Warning"),
			TEXT("The warning of your suit when you take damage: for things that need you now.") },
		{ TEXT("Alert"), TEXT("/Game/WwiseAudio/Events/Buildable/Factory/Fracker/Play_FrackerSmasher_Alarm.Play_FrackerSmasher_Alarm"),
			TEXT("The warning siren of the Resource Well Pressurizer: loud, made to be heard over running machines.") },
		{ TEXT("Success"), TEXT("/Game/WwiseAudio/Events/Buildable/Factory/MAM/Play_MAM_Scanner_Complete_Fanfare.Play_MAM_Scanner_Complete_Fanfare"),
			TEXT("The fanfare of a finished MAM research: for good news.") },
	};
	return Sounds;
}

int32 AMRules::GetSoundIndex(float Value)
{
	return FMath::Clamp(FMath::RoundToInt(Value), 0, GetSounds().Num() - 1);
}

FText AMRules::DescribeRecipe(const UObject* WorldContext, TSubclassOf<UFGRecipe> Recipe)
{
	if (!Recipe)
	{
		return FText::GetEmpty();
	}
	auto Describe = [](const TArray<FItemAmount>& Amounts)
	{
		TArray<FString> Parts;
		for (const FItemAmount& Amount : Amounts)
		{
			const EResourceForm Form = UFGItemDescriptor::GetForm(Amount.ItemClass);
			const bool bFluid = Form == EResourceForm::RF_LIQUID || Form == EResourceForm::RF_GAS;
			const FString Count = bFluid ? FString::Printf(TEXT("%g m3"), Amount.Amount / 1000.f) : FString::FromInt(Amount.Amount);
			Parts.Add(FString::Printf(TEXT("%s %s"), *Count, *UFGItemDescriptor::GetItemName(Amount.ItemClass).ToString()));
		}
		return FString::Join(Parts, TEXT(" + "));
	};
	return FText::FromString(FString::Printf(TEXT("%s  ->  %s"),
		*Describe(UFGRecipe::GetIngredients(WorldContext, Recipe)), *Describe(UFGRecipe::GetProducts(Recipe))));
}

float AMRules::CleanValue(const FValueInfo& Info, float Value)
{
	if (!Info.bNeeded)
	{
		return 0.f;
	}
	if (Value <= 0.f && Info.Min > 0.f)
	{
		return Info.Default;
	}
	return FMath::Clamp(Value, Info.Min, Info.Max);
}

bool AMRules::IsConditionAvailable(EAMCondition Condition, const UObject* Machine)
{
	if (Condition == EAMCondition::ModCondition)
	{
		// Another mod's conditions: its building has some (which one: the rule's ModFunction).
		return Machine && AMModHooks::HasConditions(Machine);
	}
	// World events belong to the HUB, never to a machine.
	if (IsWorldCondition(Condition))
	{
		return false;
	}
	// Wrong input / Input correct watch what arrives on an input belt: not for a building without
	// an input port (the HUB's biomass burners).
	if (Machine && (Condition == EAMCondition::WrongInput || Condition == EAMCondition::InputCorrect) && !AMTY_HasBeltInput(Machine))
	{
		return false;
	}
	const bool bStorageEvent = Condition >= EAMCondition::StorageFull && Condition <= EAMCondition::ItemCountBelow;
	const bool bGeneratorEvent = Condition >= EAMCondition::FuelEmpty && Condition <= EAMCondition::FuseReset;
	const bool bSwitchEvent = IsSwitchCondition(Condition);
	if (!Machine)
	{
		return true;
	}
	// A Power Storage only reads its grid's batteries; nothing else has these.
	const bool bBatteryEvent = Condition >= EAMCondition::BatteryAbove && Condition <= EAMCondition::BatteryEmptiesWithin;
	if (Machine->IsA<AFGBuildablePowerStorage>())
	{
		return bBatteryEvent;
	}
	if (bBatteryEvent)
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableCircuitSwitch>())
	{
		return bSwitchEvent;
	}
	if (Machine->IsA<AFGBuildablePipelinePump>())
	{
		// Flow; a pump (it has power) also power. No standby: their windows have no standby button.
		const AActor* PumpActor = Cast<AActor>(Machine);
		const bool bPowered = PumpActor && PumpActor->FindComponentByClass<UFGPowerConnectionComponent>() != nullptr;
		switch (Condition)
		{
		case EAMCondition::FlowAbove:
		case EAMCondition::FlowBelow:
			return true;
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
			return bPowered;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGBuildableRailroadSignal>())
	{
		return IsSignalCondition(Condition);
	}
	const bool bPlatformEvent = Condition == EAMCondition::PlatformBusy || Condition == EAMCondition::PlatformIdle;
	const bool bVehicleEvent = Condition == EAMCondition::VehicleArrives || Condition == EAMCondition::VehicleLeaves
		|| (Condition >= EAMCondition::TransferAbove && Condition <= EAMCondition::MaxTransferBelow);
	if (Machine->IsA<AFGBuildableDockingStation>())
	{
		// A freight platform and a station in one, with a fuel slot and power (no standby button).
		if (IsFluidTruckStation(Machine) && (Condition == EAMCondition::ItemCountAbove || Condition == EAMCondition::ItemCountBelow))
		{
			return false;
		}
		switch (Condition)
		{
		case EAMCondition::FuelEmpty:
		case EAMCondition::FuelAvailable:
		case EAMCondition::FuelBelow:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
			return true;
		default:
			return bStorageEvent || bPlatformEvent || bVehicleEvent;
		}
	}
	if (Machine->IsA<AFGBuildableDroneStation>())
	{
		// Drones come and go, fuel slot, input / output full, power (no actions: the port has no settings).
		switch (Condition)
		{
		case EAMCondition::VehicleArrives:
		case EAMCondition::VehicleLeaves:
		case EAMCondition::PlatformBusy:
		case EAMCondition::PlatformIdle:
		case EAMCondition::InputFull:
		case EAMCondition::InputNotFull:
		case EAMCondition::OutputFull:
		case EAMCondition::OutputNotFull:
		case EAMCondition::OutgoingCountAbove:
		case EAMCondition::OutgoingCountBelow:
		case EAMCondition::IncomingCountAbove:
		case EAMCondition::IncomingCountBelow:
		case EAMCondition::OutgoingRateAbove:
		case EAMCondition::OutgoingRateBelow:
		case EAMCondition::IncomingRateAbove:
		case EAMCondition::IncomingRateBelow:
		case EAMCondition::FuelEmpty:
		case EAMCondition::FuelAvailable:
		case EAMCondition::FuelBelow:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
			return true;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGCentralStorageContainer>())
	{
		// Dimensional Depot uplink: its one-slot input (full / empty), the depot's item counts, power.
		switch (Condition)
		{
		case EAMCondition::StorageFull:
		case EAMCondition::StorageNotFull:
		case EAMCondition::StorageEmpty:
		case EAMCondition::StorageNotEmpty:
		case EAMCondition::DepotCountAbove:
		case EAMCondition::DepotCountBelow:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
			return true;
		default:
			return false;
		}
	}
	if (Condition == EAMCondition::DepotCountAbove || Condition == EAMCondition::DepotCountBelow)
	{
		return false;
	}
	// The drone port's own conditions exist nowhere else.
	if (Condition >= EAMCondition::OutgoingCountAbove && Condition <= EAMCondition::IncomingRateBelow)
	{
		return false;
	}
	if (bVehicleEvent)
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableTrainPlatformCargo>())
	{
		// Like a container (items) / a fluid buffer (no item counts), and busy / not busy.
		if (IsFluidPlatform(Machine) && (Condition == EAMCondition::ItemCountAbove || Condition == EAMCondition::ItemCountBelow))
		{
			return false;
		}
		return bStorageEvent || bPlatformEvent;
	}
	if (bPlatformEvent)
	{
		return false;
	}
	const bool bStationEvent = Condition == EAMCondition::TrainArrives || Condition == EAMCondition::TrainLeaves || Condition == EAMCondition::TransferDone;
	if (Machine->IsA<AFGBuildableRailroadStation>())
	{
		return bStationEvent;
	}
	if (bStationEvent)
	{
		return false;
	}
	if (IsSignalCondition(Condition))
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableResourceSink>())
	{
		// Only the coupons (a world number), like the MAM's alarms.
		return Condition == EAMCondition::CouponsAbove || Condition == EAMCondition::CouponsBelow;
	}
	if (Condition == EAMCondition::FlowAbove || Condition == EAMCondition::FlowBelow
		|| Condition == EAMCondition::CouponsAbove || Condition == EAMCondition::CouponsBelow)
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableManufacturer>())
	{
		return !bStorageEvent && !bGeneratorEvent && !bSwitchEvent;
	}
	if (Machine->IsA<AFGBuildableStorage>() || Machine->IsA<AFGBuildablePipeReservoir>())
	{
		// Fluid buffers: like containers (full, empty, filled above / below), without item counts.
		if (Machine->IsA<AFGBuildablePipeReservoir>() && (Condition == EAMCondition::ItemCountAbove || Condition == EAMCondition::ItemCountBelow))
		{
			return false;
		}
		return bStorageEvent;
	}
	if (Machine->IsA<AFGBuildableFrackingActivator>())
	{
		// Resource Well Pressurizer: running, standby, power (it feeds the well's extractors, no items of its own).
		switch (Condition)
		{
		case EAMCondition::StartsProducing:
		case EAMCondition::StopsProducing:
		case EAMCondition::Paused:
		case EAMCondition::Resumed:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
		case EAMCondition::FuseBlown:
		case EAMCondition::FuseReset:
			return true;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGBuildablePowerBooster>())
	{
		// Alien Power Augmenter: running, its optional alien fuel, power, fuse (no standby button).
		switch (Condition)
		{
		case EAMCondition::StartsProducing:
		case EAMCondition::StopsProducing:
		case EAMCondition::FuelEmpty:
		case EAMCondition::FuelAvailable:
		case EAMCondition::FuelBelow:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
		case EAMCondition::FuseBlown:
		case EAMCondition::FuseReset:
			return true;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGBuildableGeneratorFuel>())
	{
		switch (Condition)
		{
		case EAMCondition::StartsProducing:
		case EAMCondition::StopsProducing:
		case EAMCondition::Paused:
		case EAMCondition::Resumed:
		case EAMCondition::InputFull:
		case EAMCondition::InputNotFull:
		case EAMCondition::WrongInput:
		case EAMCondition::InputCorrect:
		case EAMCondition::FuelEmpty:
		case EAMCondition::FuelAvailable:
		case EAMCondition::FuelBelow:
		case EAMCondition::LoadAbove:
		case EAMCondition::LoadBelow:
		case EAMCondition::FuseBlown:
		case EAMCondition::FuseReset:
			return true;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGBuildableFrackingExtractor>())
	{
		// Resource well extractor: no standby or clock speed of its own (its pressurizer has them).
		if (Condition == EAMCondition::Paused || Condition == EAMCondition::Resumed)
		{
			return false;
		}
	}
	if (Machine->IsA<AFGBuildableResourceExtractor>())
	{
		switch (Condition)
		{
		case EAMCondition::OutputFull:
		case EAMCondition::OutputNotFull:
		case EAMCondition::StartsProducing:
		case EAMCondition::StopsProducing:
		case EAMCondition::LosesPower:
		case EAMCondition::GetsPower:
		case EAMCondition::Paused:
		case EAMCondition::Resumed:
		case EAMCondition::ProductivityBelow:
		case EAMCondition::ProductivityAbove:
			return true;
		default:
			return false;
		}
	}
	return false;
}

bool AMRules::IsActionAvailable(EAMAction Action, const UObject* Machine)
{
	if (!Machine || IsWorldAction(Action))
	{
		return true;
	}
	if (IsModAction(Action))
	{
		// Another mod's actions: its building has some (which one: the rule's ModFunction).
		return AMModHooks::HasActions(Machine);
	}
	if (Action == EAMAction::PointToThis)
	{
		// Every machine that has actions of its own (not the HUB, the MAM, batteries, signs, lights, belts).
		if (Machine->IsA<AFGBuildableTradingPost>() || Machine->IsA<AFGBuildableMAM>() || Machine->IsA<AFGBuildablePowerStorage>())
		{
			return false;
		}
		for (uint8 Other = 0; Other < static_cast<uint8>(EAMAction::Count); ++Other)
		{
			const EAMAction OtherAction = static_cast<EAMAction>(Other);
			if (OtherAction != EAMAction::PointToThis && !IsWorldAction(OtherAction) && IsActionAvailable(OtherAction, Machine))
			{
				return true;
			}
		}
		return false;
	}
	if (Machine->IsA<AFGBuildablePowerStorage>())
	{
		// Nothing to switch on a battery: it only rings alarms.
		return false;
	}
	if (Machine->IsA<AFGBuildablePipelinePump>())
	{
		// Only what the valve's window has: the flow limit; and flushing its network.
		return Action == EAMAction::SetFlowLimit || Action == EAMAction::FlushNetwork;
	}
	if (Machine->IsA<AFGBuildablePipeReservoir>())
	{
		return Action == EAMAction::FlushBuffer || Action == EAMAction::FlushNetwork;
	}
	if (Machine->IsA<AFGBuildableRailroadSignal>())
	{
		return IsSignalAction(Action);
	}
	if ((Action == EAMAction::OverflowOn || Action == EAMAction::OverflowOff) && !HasPassWrongItems(Machine))
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableDroneStation>())
	{
		return Action == EAMAction::DeleteOutgoing || Action == EAMAction::DeleteIncoming;
	}
	if (Action == EAMAction::DeleteOutgoing || Action == EAMAction::DeleteIncoming)
	{
		return false;
	}
	const bool bPlatformAction = Action == EAMAction::LoadMode || Action == EAMAction::UnloadMode;
	if (Machine->IsA<AFGBuildableDockingStation>())
	{
		return bPlatformAction || Action == EAMAction::DeleteContents
			|| Action == EAMAction::ReplaceFuelOn || Action == EAMAction::ReplaceFuelOff
			|| Action == EAMAction::HoldVehicles || Action == EAMAction::ReleaseVehicles;
	}
	if (Action == EAMAction::ReplaceFuelOn || Action == EAMAction::ReplaceFuelOff
		|| Action == EAMAction::HoldVehicles || Action == EAMAction::ReleaseVehicles)
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableTrainPlatformCargo>())
	{
		return bPlatformAction || Action == EAMAction::DeleteContents;
	}
	if (bPlatformAction)
	{
		return false;
	}
	const bool bStationAction = Action == EAMAction::StationText || Action == EAMAction::StationName;
	if (Action == EAMAction::StationText && Machine->IsA<AFGBuildableCircuitSwitch>())
	{
		// A power switch's display (its building tag sign): like a station's.
		return true;
	}
	if (Machine->IsA<AFGBuildableRailroadStation>())
	{
		// No on / off (the station has none): only its display.
		return Action == EAMAction::StationText;
	}
	if (bStationAction)
	{
		return false;
	}
	if (IsSignalAction(Action))
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableResourceSink>())
	{
		// Its only switch: on / standby.
		return Action == EAMAction::Pause || Action == EAMAction::Resume || Action == EAMAction::TogglePause;
	}
	if (Action == EAMAction::SetFlowLimit || Action == EAMAction::FlushNetwork || Action == EAMAction::FlushBuffer)
	{
		return false;
	}
	if (Machine->IsA<AFGBuildableCircuitSwitch>())
	{
		// Set priority: priority switches only.
		return IsSwitchAction(Action) && (Action != EAMAction::SetPriority || Machine->IsA<AFGBuildablePriorityPowerSwitch>());
	}
	if (Machine->IsA<AFGBuildableManufacturer>())
	{
		// Somersloop amplification: machines with Somersloop slots only.
		return Action != EAMAction::DeleteContents && !IsSwitchAction(Action)
			&& (Action != EAMAction::SetAmplification || GetAmplificationSlots(Machine) > 0);
	}
	if (Machine->IsA<AFGCentralStorageContainer>())
	{
		// Only its input: what waits to be uploaded (the depot itself is never touched).
		return Action == EAMAction::DeleteInput;
	}
	if (Machine->IsA<AFGBuildableStorage>())
	{
		return Action == EAMAction::DeleteContents;
	}
	if (Machine->IsA<AFGBuildableFrackingActivator>())
	{
		// Standby and clock speed (the well's extraction follows it).
		return Action == EAMAction::Pause || Action == EAMAction::Resume || Action == EAMAction::TogglePause
			|| Action == EAMAction::SetClockSpeed;
	}
	if (Machine->IsA<AFGBuildablePowerBooster>())
	{
		// No standby button: its only action is deleting the fuel.
		return Action == EAMAction::DeleteInput;
	}
	if (Machine->IsA<AFGBuildableGeneratorFuel>())
	{
		switch (Action)
		{
		case EAMAction::Pause:
		case EAMAction::Resume:
		case EAMAction::TogglePause:
		case EAMAction::SetClockSpeed:
		case EAMAction::DeleteInput:
			return true;
		default:
			return false;
		}
	}
	if (Machine->IsA<AFGBuildableFrackingExtractor>())
	{
		// Its window has no standby or clock speed (the pressurizer drives the well).
		return Action == EAMAction::DeleteOutput;
	}
	if (Machine->IsA<AFGBuildableResourceExtractor>())
	{
		switch (Action)
		{
		case EAMAction::Pause:
		case EAMAction::Resume:
		case EAMAction::TogglePause:
		case EAMAction::SetClockSpeed:
		case EAMAction::DeleteOutput:
			return true;
		default:
			return false;
		}
	}
	return false;
}

bool AMRules::HasPassWrongItems(const UObject* Machine)
{
	// The Output overflow option: production machines, once "Output Overflow" is researched in the MAM.
	return Machine && Machine->IsA<AFGBuildableManufacturer>() && AMResearch::IsOverflowUnlocked(Machine);
}

bool AMRules::ConditionNeedsItem(EAMCondition Condition)
{
	return Condition == EAMCondition::ItemCountAbove || Condition == EAMCondition::ItemCountBelow
		|| (Condition >= EAMCondition::OutgoingCountAbove && Condition <= EAMCondition::IncomingCountBelow)
		|| Condition == EAMCondition::DepotCountAbove || Condition == EAMCondition::DepotCountBelow;
}
