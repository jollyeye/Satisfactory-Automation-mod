# Automated Machines — design

A Satisfactory mod that lets the player automate the machines they already have. Machines **fire events** when their status changes, and other machines **react** to those events. No programming: the player types event names and picks actions from lists.

The name starts with "Automated" on purpose: players who come back after months away should recognise the mod in their mod list at once. It automates existing machines; it does not add new "automatic machines".


## Words in the game (decided 18 Nov 2026, after player feedback)
"Alarm" is gone from everything players see:
- **Event** (was Alarm): a name machines trigger and others listen to. "Event Name", "+ Add event", "On Event / Do", "+ Listen to an event", "Events Overview", "Triggered by".
- **Trigger / triggers / triggered** (was ring / rings / rung): "triggers when the output fills", "when the event is triggered".
- **Condition** (was machine / world event): what makes a machine trigger an event, e.g. Input full, Milestone completed. "Machine Condition", "World Condition".
These docs and the code still say "alarm" / "ring" / "event" (`Event` field, `FireEvent`, `ClearAlarm`, ...) in their old sense in many places: in docs written before this date, read "alarm" as event and "machine / world event" as condition. Save data is unchanged (the names were always stored in `Event`).


## Machine Automation tab: card layout (decided 18 Nov 2026, from a mockup)
For machines (production, extractors, generators, storage, stations, switches, Power Storage...), and since 18 Nov 2026 also the HUB (world conditions and world actions, title "The HUB", no Copy / Paste, no option) and the MAM. The Events Overview keeps its table. A machine with no condition at all gets no "+ condition"; its Conditions card says "There are no conditions to check on <machine name>." Both cards are always there: where nothing can be done (the MAM, a Power Storage, a machine with no available action) the Actions card has no "+ event" and says why.
- **Top:** the machine's name, centred and large; **Copy** and **Paste** (the automation only) on the right.
- **Two cards side by side:**
  - **Conditions** with an orange **+ condition** button. One line per condition: `Condition name   [ 50 % ]  ->  [ EVENT ]  bin`. A percentage shows as a bar filled in orange to the value; an item count shows the number and a small square with the item's icon (click to pick the item). The event name is typed (orange), with the names in use suggested under it.
  - **Actions** with an orange **+ event** button (listen to an event). Each event is a header `EVENT NAME ...  + action  bin`, its actions indented under it: `Action name   [value]  bin`, the value a switch (Running, Power...), a bar (clock speed), a dropdown (sound, recipe) or a text field (message).
- **Empty card:** an explanation in its middle of what conditions / actions are and how to add one.
- **Bottom:** the machine's option on the left (**Overflow** switch); on the right the **info line** "Title: what it does", for what was last pointed at or picked. The side info panel is gone.
- Colours: the game's dark greys with the mod's orange (the mockup's light greys were taken as a wireframe).
- **Adding (18 Nov 2026, second pass):** "+ condition" opens the condition picker; the picked condition becomes a row, then its event name is typed. "+ event" opens the event picker, then the action picker; the group appears with that first action. A placed row's condition, and a group's event, cannot be changed (remove and add again): no row ever changes shape.
- **Info line:** 3 lines at most, never stretching the page: the description's first paragraph, else its first sentence, else nothing. It follows the mouse: pointing at a row, an event header or an add button explains it.
- **Values:** numbers in white; a percentage bar can be dragged with the mouse (the number on it can still be clicked to type).


## Events Overview (decided 18 Nov 2026)
The HUB's second tab, in the card style.
- **Also in the inventory** (decided 6 Dec 2026, GitHub #6): the inventory window (Tab key) gets a second tab, **Events Overview**, next to its Inventory tab, so events can be read anywhere without walking to the HUB. Same page, same actions (search, sort, lists, locate, bins). On it the inventory slots are hidden; the Inventory tab brings them back. The inventory always opens on the Inventory tab.
- **Left card:** a **search** field (filters events by name) and the table **Event | Triggered by | Listening | Last triggered | bin**. Click a column's name to sort by it; again to reverse; an arrow shows the order. Last triggered reads "12s ago", "18m ago", "3h ago", "2d ago" or "Never" (orange within the last minute) and counts on by itself; it is kept in the save.
- **One bin per event:** held 1.2 s, a circle fills up clockwise on the bin itself (no popup), then the event is deleted everywhere: from every machine (and the HUB / MAM) triggering it and every listener (actions, sign designs, light and belt settings). Let go before: nothing happens.
- A count of 0 shows in orange (the event is half-made).
- **Right card:** click a count to list its machines, nearest first, each with a Locate button and a bin: a click removes the event from that machine only (its conditions, or its actions / design for it); the machine stays. A bin, not an "unlink" icon (decided 18 Nov 2026): the bin already means "remove this from here" everywhere in the mod.
- **Info line** at the bottom right, like the machine tabs.
The same 1.2 s ring replaces the popup on the bin of an event with several actions in a machine tab.


## AND between events (decided 18 Nov 2026, option 2)
- An event is **active** while at least one of the conditions triggering it is true (checked every second). A condition that is only a moment (train arrives, recipe changed, milestone / research completed) makes its event active only at that moment.
- In the Actions card an event header has **+ and**: pick another event. The header then reads `PLATES BACKED UP  and  POWER LOW`, and its actions run when **one of these events is triggered while all the others are active** (once, also if two of them are triggered at the same time).
- A group is its event plus its AND events: the same event can have a plain group and AND groups side by side. To undo an AND, remove the group and add it again.
- Deleting an event (Events Overview) also removes the AND actions that need it. The Listening count includes AND listeners.
- Signs, lights, splitters and the merger stay one event per setting (no AND).

## Words the player sees

No programming words in the game. Decided 4 Nov 2026:

| In the game | In the code and these notes |
|-------------|-----------------------------|
| **alarm** (e.g. `PLATES BACKED UP`) | event |
| **ring** an alarm ("Ring PLATES BACKED UP when Output full") | fire an event (fire rule) |
| **action** ("Pause when alarm PLATES BACKED UP") | reaction |

Sections of the Automation tab: **ALARMS** and **ACTIONS**; buttons **+ Add alarm**, **+ Add action**.

## Decisions so far

### Events

- An event is just a **name the player types**, e.g. `PLATES BACKED UP`.
- Event names are **always uppercase**. Whatever the player types is converted to uppercase as they type.
- While typing, a **dropdown of suggestions** shows existing event names that match, so the same event is not created twice with small differences.
- Event names live in **one world-wide list**, saved with the game. Any machine anywhere can fire or listen to any event.
- **No renaming.** To fix a name, the player creates a new event with the correct name and uses it instead.
- **Unused events are deleted automatically:** an event that no machine fires or listens to any more disappears from the list.

### On a machine: two lists

Every row reads as a plain sentence: **what happens first, the cause second.** That reads more naturally for non-programmers than "when X, do Y".

**Fire events (fire... when...)** — the machine watches its own status and fires an event when the status changes:

```
AUTOMATION — Constructor (Iron Plate)

Fire event                     when
[PLATES BACKED UP      ]       [Output full      ▼]
[PLATES FLOWING        ]       [Output not full  ▼]
[+ add]
```

**Reactions (do... when...)** — the machine listens to events and acts:

```
AUTOMATION — Smelter (Iron Ingot)

Do                     when event
[Pause         ▼]      [PLATES BACKED UP    ▼]
[Resume        ▼]      [PLATES FLOWING      ▼]
[Pause         ▼]      [POWER LOW           ▼]
[+ add]
```

- **Every row acts on its own.** In the example the Smelter pauses when `PLATES BACKED UP` fires *or* when `POWER LOW` fires; each row simply tries to pause it. Pausing a machine that is already paused does nothing.
- No "all of these at once" combinations for now.
- A machine can have **any number** of rows. No limit for now; if many automated machines cause lag, we add a limit or optimise later.

### Freight platforms (7 Nov 2026)

- Item platform: the container's alarms (Full / Not full, Empty / Not empty, Filled above / below, Item count above / below); fluid platform: the same without item counts (like the fluid buffer).
- Both: **Busy** / **Not busy** (a docked train being loaded / unloaded, not finished yet).
- Actions: **Load mode** with the on / off switch (on = load into trains, off = unload them), Delete contents.

### Power Storage (14 Nov 2026, to test)

- Automation tab in the Power Storage window (one page). **Alarms only**: a battery has nothing to switch, so the Actions section is hidden.
- Alarms read the batteries of the **power grid** together (the totals of the game's power graph): **Charge above / below** N %, **Batteries full**, **Batteries empty**, **Charging**, **Discharging**, **Empties within** N min (while discharging, the game's own time-left).
- **One alarm list per grid.** Editing one battery's alarms replaces the others' of its grid; when grids join, every battery gets all their alarms together (duplicates removed), and the player deletes what is not wanted. Each alarm rings **once per grid** (the first battery by name checks for all).

### Truck stations (7 Nov 2026, not tested yet)

- Automation tab in the truck station window (one page). The window has **no standby button**: no Running action, no Paused / Resumed.
- Alarms: the container's (fluid stations: without item counts), **Busy** / **Not busy** (loading / unloading a docked vehicle), **Vehicle arrives** / **Vehicle leaves** (trucks, tractors, explorers), the fuel slot (**Out of fuel**, **Has fuel**, **Fuel below** N items; the generator alarms, reworded for both), power (Loses / Gets power).
- Transfer alarms (7 Nov 2026): **Transfer rate above / below** (items/min) and **Max transfer above / below** (stacks/min), the two rates of its window.
- Actions: **Load mode** (on = load into vehicles, off = unload them), **Replace differing fuel** (the window's "Replace Differing Fuel" switch: on swaps a docked vehicle's other fuel for the station's), Delete contents.

### Train stations (7 Nov 2026)

- Automation tab in the station window (sliding pages, like the production window).
- Alarms: Train arrives (docks or stops), Train leaves, Docking done (its platforms finished; renamed from "Transfer done" 7 Nov 2026: the transfer itself is tracked on the freight platforms).
- Action: **Display text** (a text field): the station's display (its 3D sign, `UFGTextRenderer`) shows the text; empty shows its name again. The station is **not renamed** (map, timetables keep the name; decided 7 Nov 2026). Only the picture changes, re-drawn every second on every machine from our replicated entry: nothing in the game's data.
- No on / off: stations have no standby.
- Train arrives / leaves: a train with `IsDocked()` whose `mDockedAtStation` is this station (the station's own docking status and docked vehicle stay empty: tested 7 Nov 2026). A station without freight platforms has no docking (trains only stop): a train standing (under 1 m/s) on the station (its bounds + 2 m) counts as arrived.
- **States left by actions are released when their actions go** (7 Nov 2026): a signal with no Blocked action left is unblocked, a station with no Display text action left shows its name (`ReleaseActionStates`, on every rules change and alarm removal).

### Railway signals (started 7 Nov 2026)

- Alarms: Turns red, Turns green (green = clear or dock), Train on track, Track empty (the track the signal guards; renamed from "block" so it is not mixed up with the Block action). Tested 7 Nov 2026: blocking works; a train already far enough into the guarded track has it reserved and is not stopped.
- Action: **Blocked** with the on / off switch (on = Block, off = Unblock), kept per signal and saved in our data only. A blocked signal shows red and trains entering its block through it wait; a train already past or committed is not stopped. Without the mod every signal works normally (nothing written into the game's data).
- How: hooks on the game's block (`HasOverlappingTrains` / `HasOverlappingApprovedReservations` answer "busy" for reservations entering through a blocked signal; `GetAspectFor` answers red). `AMSignal` in `Automation/AMSignal.*`.

### Actions grouped by alarm (decided 6 Nov 2026, option A)

- The Actions panel shows one block per alarm: a header with the alarm (a dropdown: changing it moves all the block's actions) and a bin, the alarm's actions under it (moved right, no alarm column), and "+ action" under them. The panel's button is "+ Listen to an alarm" (a new block, its alarm chosen in its header). Same in the HUB.
- The bin of a block with several actions must be held down (the big bin, 2.5 s); with one action a click removes it.
- Second version (6 Nov 2026, after testing the first): every action is one line, as high as the value lines: `[ Set clock speed   [100] % ] [bin]`. An action cannot be changed, only its value (number, recipe, sound, message text) or removed; "+ action" opens the list of actions to add. Pause / Resume are one action **Running** with the options' on / off switch (on = runs, off = standby: like the game's standby lever, where 1 runs and 0 stands by; renamed from "Standby", whose on meant paused and read backwards); Turn on / Turn off are one **Power** with the switch. The alarm in the header can still be changed.
- One alarm cannot have the same action twice (two messages) or two of a kind (Pause / Resume / Pause or resume; Turn on / Turn off / Turn on or off): the Do list hides them, "+ action" picks the first free one.
- Saved as before (each action with its alarm): only the drawing changed. A header cannot take an alarm that already has its own block here.
- The Alarms panel stays as it is.

### World actions: the Automation tab of the HUB terminal (decided 4 Nov 2026)

Some actions have nothing to do with a machine: they only need to hear an alarm (Show message; later maybe a sound, ringing another alarm, "A and B rang"). They live in an **Automation tab of the HUB terminal**, next to Milestones.

- The HUB **listens**: "when alarm X rings, do Y". It also **rings** alarms on **world events** (decided 5 Nov 2026): its Alarms section has "+ Add alarm" and the World Event column offers world events only (machines never offer them). First world event: **Milestone completed** (any milestone, by any player). The **MAM** has its own Automation tab too (decided 5 Nov 2026): alarms only, on its world event **Research completed**; what happens when they ring is set on machines, signs or the HUB. World events are rung by the world itself (the message says "Rung by the MAM (research name)"), so the HUB and the MAM have no locate button in the overview, and neither does a machine you are already standing next to. More later (night falls, a fuse blows, power storage low). The Alarms Overview counts the HUB as a ringer ("The HUB (world events)").
- World actions: **Show message** (our notification: Wi-Fi icon, the alarm's name, your text or "Rung by <machine>"; stacked at the side with the game's notifications) and **Play sound** (one of 5 short game sounds: Blip, Ping, Warning, Alert, Success), for every player.
- Show message moves there from the machines; machine rules with Show message from older saves are moved to the HUB on load.

### Alarms Overview: a second HUB tab (decided 5 Nov 2026)

A table of every alarm in the world, to find alarms that are only half made (someone listens but nobody rings it, or the other way round):

| Name | Rung by | Listening |
|---|---|---|
| PLATES BACKED UP | 3 [bin] | 2 [bin] |

- **Rung by**: how many machines ring the alarm. Its bin removes the alarm's rows from every machine that rings it.
- **Listening**: how many machines, signs and the HUB do something when it rings. Its bin removes every action on that alarm, and the signs' designs for it (a sign with no designs left goes back to its normal design).
- The alarm name takes the rest of the row; the two count columns are fixed.
- A count of 0 shows "nobody" in orange. **Bins are held down for 2.5 seconds**: a big bin in the middle of the screen fills up from the bottom, from transparent to solid white, with "Hold to remove ..." under it; letting go earlier removes nothing. Pointing at a bin says what it will remove. Pointing at a name explains the alarm (who rings it, who listens); names are not clickable.
- **Two regions** (5 Nov 2026, second look): the page is as wide as the HUB's Select Milestone page; left the Alarms table, right a **Machines** region, empty at first with a line saying how to fill it. **Machine lists**: clicking a count (Rung by / Listening) shows in the Machines region the list of who rings / listens to it, nearest first: `[machine icon] [name] [distance] [locate] [bin]` (signs and the HUB too). Clicking the same cell again closes it; another count cell swaps to its list (one list at a time). The bin removes the alarm from that machine only (hold 2.5 s like the others). Built for thousands of machines: the rows are made 50 per frame behind a progress bar, the list scrolls in the region. **Locate** (decided 5 Nov 2026): like the resource scanner, without a scan: the scanner's ping sound, the machine's icon on the compass and the map (only for the player who asked), and a ring effect pulsing on the machine, until the player gets within 8 m of it (a foundation; or 15 minutes, or locate clicked again); on the compass it behaves like an ore (top row, stays at the edge when not ahead). The bin of a single machine removes at once (no hold).
- Same class as the Automation tab (`UAMAutomationTab`), hooked a second time into the HUB with the name `AM_OverviewTab`; the name switches it to overview mode. Clearing goes to the server (`ServerClearAlarm`).

### Unlock

- Unlocked by a **MAM research, as early in the game as possible**, so players can use it from the start.
- Exact research tree and cost: to decide (see open questions).

### What can be automated (eventually)

Everything that has a switch or an internal state that can change:

- every production machine (Smelter, Constructor, Assembler, Foundry, Manufacturer, Refinery, Blender, Packager, Particle Accelerator, Converter, Quantum Encoder, ...)
- generators and extractors (miners, water extractors, oil pumps, resource well pressurizers)
- storage containers (fill level: empty, full, above / below a level)
- railway signals
- power switches and other switchable buildings

**We build one machine type at a time**, starting with **the Smelter and the Constructor**. Both are the same kind of building in the game's code (manufacturers), so one implementation proves the whole system (events, UI, save, multiplayer) on two machines, and a Smelter → Constructor chain can be tested at once. The others then reuse it.

### UI

- **Dropdowns** (decided 5 Nov 2026): every dropdown (Machine Event, Do, On Alarm, Recipe, Sound, Item) opens a window floating over the page, starting where the dropdown is: a search box on top (type to filter, Enter picks the first), the choices under it in a scrolling list, with icons for items. A click outside closes it.

- **No new windows.** The Automation section is **added to the game's existing window** of the machine (a new tab, or a panel inside the window, whichever the game's widget allows).
- Only buildings that have **no window at all** (possibly rail signals, power switches...) get a small window of our own.
- How: SML widget hooks can insert our widget into a named panel of a game widget. The game's widget trees are not visible in the editor (placeholder assets, like the textures in Road Maker), so first we **dump the widget tree of an open machine window to the log** in game, find the right panel, then hook into it.

### Core rule: safe to uninstall, small saves

If a player stops using the mod, **their machines must stay exactly where they are**, and the save must not be bloated while they use it.

- **We never replace or change the game's machines.** No new machine classes, no "automated smelter" building. The game's own Smelter stays a vanilla Smelter.
- **All mod data lives in one save object of our own** (a world subsystem saved with the game), not in the machines. If the mod is removed, the game simply drops that one object; every machine loads as normal.
- **Compact data:** each automated machine stores a reference to the building and its rules; a rule is its event name plus one small number (status or action). Roughly tens of bytes per rule. Machines without automation store nothing.
- **The event list is not stored separately:** it is every event name used by some rule. So an event that no rule uses any more is gone by itself (the "unused events are deleted" rule, for free).
- Dismantled machines are removed from our data automatically, so nothing piles up.
- After uninstalling, machines keep the last state the automation gave them (e.g. paused, or a changed clock speed), like any setting the player changes by hand. The mod page should say so.

### Underglow: seeing what is automated (decided 5 Nov 2026, replaces the marker)

In a crowd of machines the player must see at a glance which ones are automated, without spoiling the factory's look:

- **A glow on the floor under the machine, like a tuned car's underglow**: cyan / light blue like the build hologram, emissive so it blooms, brightest at the machine's edge and fading out about 60 cm around it with a rounded shape. Subtle and gentle, also at night: it must not wash the floor out or draw a bright rim (tuned 5 Nov 2026: fade 1.5 m wide, ending 45 cm past the machine's visible edge).
- **Projected onto the floor** (a decal), not a flat plane: it lies on whatever is below (foundations, ground, the machine underneath in a stack), and leaves the floor's own colour alone (it only adds light).
- **Signs never glow** (nothing may change how a sign looks except its own designs).
- **Never saved**: made when the world loads, from our own data; gone with the mod.
- Earlier ideas dropped: the floating Wi-Fi marker (in the way, especially on signs and stacks); a see-through overlay of the machine (would not follow animated parts such as the Constructor's arms); making the secondary colour glow (the game's paint material has no glow input; it would mean replacing the game's factory material).
- Later: the colour shows the state (e.g. flashes when an alarm rings); maybe only while the build gun is out.

### Code approach (inspired by Road Maker, not copied)

- Logic in C++; Blueprint assets generated by Python scripts where possible, as in Road Maker.
- Event list and per-machine automation settings saved in the mod's own save object (see "Core rule"), never in the game's buildings.
- Statuses read from the game's factory classes; actions use the game's own functions (e.g. pause / standby, clock speed), so machines behave exactly as if the player had done it by hand.
- Multiplayer from the start: clients send their changes to the server through a remote call object; the server runs all events and actions.

## MAM research (decided 17 Nov 2026)
The mod has its own MAM tab, **Automated Machines**:
- **Automated Machines** (cost 6 AI Limiter, 30 s): unlocks the whole mod. Before it, no window shows an Automation tab or a side list (signs, lights, splitters, merger, HUB, MAM), and no alarm rings or action runs. Rules already saved stay saved and start working once it is researched.
- **Output Overflow**, under it (cost 2 High-Speed Connector, 20 s): unlocks the Output overflow option of production machines and the Output overflow on / off actions. Before it the option is hidden and those actions are not offered; a saved "on" is dropped the next time the machine's automation is edited.
That is all: nothing else is locked.

## Open questions

1. ~~First machine~~ — decided: the Smelter and the Constructor.
2. **Where in the machine window:** a new tab, or a panel inside the existing window? Depends on what the game's widget allows (see UI).
3. ~~Multiple events~~ — decided: every row acts on its own (see "On a machine").
4. **Marker:** shape decided (flat Wi-Fi icon facing the camera, white). Still open: size, height above each machine, and the state colours.
5. **MAM research:** which research tree, which node, what cost.
6. **Statuses and actions for the Smelter and Constructor:** the exact list (see below, to confirm against the game's code).

## Machine events and actions for production machines (Smelter, Constructor, ...)

Machine events (an alarm rings when one becomes true): Output full, Output not full, Starts producing, Stops producing, Loses power, Gets power, Input missing, Input available, Paused, Resumed, Productivity below N%, Productivity above N%, Recipe changed, Input full, Input not full, Wrong input, Input correct.

Actions: Pause, Resume, Pause or resume, Set clock speed N% (within what the machine's power shards allow), Delete output, Delete input (our own functions: the items are destroyed), Change recipe (empties the input and output slots, then switches to the chosen recipe; only recipes the machine can make and the player has unlocked), Show message and Play sound (world actions, in the HUB's Automation tab).

Each one has an explanation in the tab's info panel.

### Miners (started 5 Nov 2026)

Miners have no input and no recipe, so they get fewer machine events and actions; the lists in the tab only show what the machine has.

- Machine events: Output full, Output not full, Starts producing, Stops producing, Loses power, Gets power, Paused, Resumed, Productivity below N%, Productivity above N%.
- Actions: Pause, Resume, Pause or resume, Set clock speed N%, Delete output.
- No Options (Output overflow needs input belts).
- The same rules cover the other extractors (water extractor, oil extractor, resource well extractor): they are the same kind of machine in the game. Their windows come one by one.
- The miner's window has no tabs (one page), unlike the production machines' window, so where the Automation page goes is worked out from a dump of that window.

### Storage containers (started 5 Nov 2026)

Storage Container and Industrial Storage Container (same window, `Widget_Storage`). The game has no way to empty a container except taking everything out by hand, so the mod adds one.

- Machine events: Full, Not full, Empty, Not empty, Filled above N%, Filled below N% (a slot with half a stack counts as half a slot).
- Full = the belt into it stops: every slot holds a full stack, or a belt brings an item it has no room for (in a mixed container that can happen before every slot is full). A separate "Belt blocked" event was tried and dropped (decided 5 Nov 2026): for one kind of item it is the same moment as Full, and a blocked output belt is the next machine's "Input full" / "Full".
- Item count above N / Item count below N, for one item picked under the alarm (decided 5 Nov 2026): for containers with several kinds of items, e.g. restart only the Constructor making Iron Plates when fewer than 200 are left. The item is picked in a dropdown window with the items' icons: items in this container first, then every item of the unlocked recipes. The number line reads "# [500] [icon Iron Plate]".
- Actions: Delete contents (destroyed for good, like Delete output). With Full or Filled above on the same container it becomes an overflow that throws away what nobody uses.
- The container's own events are the useful part: e.g. "Filled below 10%" rings an alarm that resumes the machines filling it, "Filled above 90%" pauses them.
- Not included for now: the Dimensional Depot uploader (its own window), fluid buffers (other kind of building).

### Copy and paste (decided 5 Nov 2026)

Automation is copied together with the game's own machine settings:

- **Ctrl+C / Ctrl+V** while looking at a machine, and **middle click** then build: everything (the game's settings and the automation).
- The window's **Copy Settings / Paste Settings** buttons: only the game's settings (e.g. a sign's design, a Smelter's recipe), as without the mod (decided 5 Nov 2026: people want to copy only a design).
- Our **Copy automation settings / Paste automation settings** buttons at the bottom of every Automation page: only the automation.
- **Middle click** (sample a building with the build gun) on an automated machine, then build: the new buildings get the same automation. The sample is **forgotten** (14 Nov 2026) when you pick a building in the build menu or leave build mode, so a building taken from the menu starts clean; sample again with one middle click.
- Only between the same machine (Constructor to Constructor, Miner Mk1 to Miner Mk1): the game's own grouping puts all production machines together, which is not wanted. Pasting replaces the machine's automation; copying a machine without automation and pasting it removes the other machine's automation (decided 5 Nov 2026).
- A notification says what was copied / pasted ("AUTOMATION COPIED: 2 alarms, 1 action").

### Fuel generators (started 5 Nov 2026: Biomass Burner first)

Biomass Burner, Coal Generator, Fuel Generator and Nuclear Power Plant are the same kind of machine in the game (one input: fuel); their windows come one by one, the Biomass Burner first.

- Machine events: Starts / Stops producing, Paused / Resumed, Out of fuel / Has fuel, Fuel below N (items in the fuel slot), Load above / below N% (how much of what it can make the grid uses), Fuse blown / Fuse reset (its grid's fuse), Input full / not full (fuel slot), Wrong input / Input correct (a belt brings something that is not fuel).
- Actions: Pause, Resume, Pause or resume, Set clock speed N%, Delete input (its fuel).
- Ideas: Load above 90% on the main generators starts backup burners; Load below 20% pauses them; Fuse blown shows a message.

### Signs: a design per alarm (decided 5 Nov 2026)

Signs only react (no machine events). The Sign Designer gets a list of designs on its left (first tabs in the title bar: crowded with many designs and too close to the close button):
`Designs: Default / PLATES BACKED UP [bin] / PLATES FLOWING [bin] / ... (scrolls) / + Auto Settings`.

- "Default" (was "Normal") is the sign's normal design; each other row is the design shown when its alarm rings. The game's own designer edits the selected row (the preview shows it). The bin on a row removes that design.
- "+ Auto Settings" opens, inside the list under it, a search field and the alarms without a design (the button reads "Cancel" meanwhile); typing a name that does not exist yet and pressing Enter makes a design for a new alarm. A new design starts as a copy of the one being edited.
- When an alarm rings, the sign shows its design and keeps it until another of its alarms rings (an alarm has no "stopped ringing"; use pairs: BACKED UP red, FLOWING green). The design showing is saved.
- Copy: Ctrl+C / Ctrl+V and middle click copy the design and the alarm designs; the window's Copy / Paste Settings buttons only the design open in the editor (any row).
- Uninstall-safe: without the mod the sign keeps the design it was showing.

### Power switches (done 5 Nov 2026)

- Automation tab in the switch window (Power Switch and Priority Power Switch share it).
- Alarms: Switched on / off; A usage > / < B usage; A power > / < B power (power = the generators' capacity on that side; each side counts its own buildings, also while the switch joins them).
- Actions: Turn on, Turn off, Turn on or off; Set priority 0-8 (priority switches only).
- An orange warning in the tab while a cable elsewhere joins grid A and B into one grid.

### Lights and light control panels: settings per alarm (started 6 Nov 2026)

- Like signs: a side list in the light window (Street Light, other lights and the Light Control Panel share one window): `Settings: Default / ALARM [bin] / ... / + Auto Settings`.
- A row's settings are the window's own controls: colour slot, intensity, night mode, on / standby. Selecting a row loads its settings into the window (and onto the light); the game's controls edit them.
- When an alarm rings, the light (a panel: all its lights) takes that alarm's settings; Default before any alarm rang. Closing the window puts back the settings it should have.
- A light with its own settings for an alarm wins over its control panel's settings for the same alarm (panels are applied first, then single lights; tested 6 Nov 2026: the street light won, and obeyed the panel again once its own alarm row was gone).
- No underglow on lights (like signs). Copy / paste and middle-click sampling carry the alarm settings.

### Wrong items on a belt (decided 4 Nov 2026)

A machine refuses an item that is not an ingredient of its recipe, so the belt stops behind it. Deleting that item was rejected: it would be a cheat. Instead:

- **Machine events "Wrong input" / "Input correct":** the first item waiting at an input belt is not an ingredient, or an input pipe carries a fluid that is not one.
- **Option "Pass wrong items through"** (section Options, at the bottom of the machine's tab; saved per machine; a machine with only this option on still gets the marker): the wrong item is taken off the belt and goes **straight onto the output belt**, never into the output slot, so production does not stop and no other machine event rings. The machine's own products have priority: the wrong item goes out only when the output has nothing to give. Nothing is created or destroyed. (First version, 4 Nov 2026, put it in the output slot: that stopped production and rang Output full; changed on 5 Nov.)
- **Option "Pass extra items through"** (6 Nov 2026, its own switch under the first one): a right item (an ingredient) waiting on an input belt while its input slot is full goes the same way, straight onto the output belt. Lets machines be chained on one belt: what one cannot take goes on to the next. Same rules: products first, an output belt needed, one waiting item per machine shared with the wrong-items option (a wrong item first).
- **Option "Output overflow"** (7 Nov 2026, replaces the two switches above with one): everything that would block an input belt, a wrong item or an ingredient whose slot is full, goes straight onto the output belt. Same rules as above. Saved as the two old flags (both set together), so old saves keep working; the switch shows on when either is set.
- **Action "Output overflow"** (7 Nov 2026): a compact switch row on every machine that has the option (on = Output overflow on). When the alarm rings it switches the machine's option on or off; the change is saved and shows in the Options switch. One per alarm (conflict family 6).
- Belts only. A pipe with the wrong fluid stays stuck (the alarm can tell you).
- This changes how factories can be built (mixed "sushi" belts, machines as filters). Idea, not decided: unlock the option together with the Smart Splitter.

### Underglow: circuit lines (7 Nov 2026, to test)

The glow under automated machines is now a **circuit-board pattern**: cyan traces (40 cm grid, and a fainter 20 cm one) with 45-degree bends and round pads, glowing over a faint cyan light, with the same soft fade at the edge. It reaches up to 1.3 m and fades out between 40 cm and 1.1 m, so the lines climb a little onto the machine (also on its sides: the wall limit is gone). Made so machines whose mesh hides the old flat glow (the truck station) still show it.
- **HUB and MAM glow too** (7 Nov 2026): the HUB while it has alarms or world actions in its Automation tab, every MAM while the MAM tab has alarms.
- **Glow on surfaces facing down** (7 Nov 2026): a decal lights nothing (global illumination ignores it), and a real light per machine was judged too expensive. Instead a second decal projects the old soft glow (no circuit lines) **up** from the floor, over the same footprint, to 3 m above the machine's top: only surfaces facing down take it (machine overhangs, the ceiling or floor above), fading out with height, so the glow seems to light them.


### Drone Port
Alarms and two actions, delete outgoing items and delete incoming items (outgoing and incoming item counts and rates, separately): drone arrives / leaves, busy / idle, input full / not full, output full / not full, fuel empty / available / below, loses / gets power. Actions: delete outgoing items, delete incoming items.

### Smart / programmable splitters and priority mergers: settings per alarm (14 Nov 2026, tested with flowing items)

- Same side list as lights (`Settings: Default / ALARM [bin] / ... / + Auto Settings`) in the three windows (Smart Splitter, Programmable Splitter, Priority Merger). The programmable splitter is the same class as the smart one.
- A row is the machine's own settings: a splitter's sort rules (item and output, as the game's window shows), a merger's priority per input. Selecting a row puts its settings on the machine and the game's window follows; the game's controls edit the machine, and the edits are read back into the selected row.
- When an alarm rings the machine takes that alarm's settings and keeps them until another of its alarms rings (alarms have no "stopped"; use pairs). Default before any alarm rang.
- No conditions and no Automation tab: a splitter or merger measures nothing here. They get the underglow like other machines while they have alarm settings (they are big and boxy).
- Copy / paste and middle-click sampling carry the alarm settings. Saved small: only the rules (item class and output index per rule). Uninstall-safe: without the mod the machine keeps the rules it had.

## Game updates (18 Nov 2026)

A game update can change the game's code under the mod. When it does, the mod **pauses instead of crashing**: no tabs, no events, no actions, and the automation of every machine stays saved as it was. Players see one message after loading: "Automated Machines paused: this game update changed the game's code. The mod is paused (your automation is kept) until it is updated for this game version." A mod update built for the new game version brings everything back.

## Somersloop amplification (decided 20 Nov 2026, from GitHub issue #1; done and tested 21 Nov 2026)
- An action **Somersloop amplification** on production machines that have Somersloop slots. Its value is a level picked in a dropdown: the machine's own levels, 1 + filled slots / slots (one slot: 1x, 2x; two: 1x, 1.5x, 2x; four: 1x, 1.25x, 1.5x, 1.75x, 2x). A new action starts at 2x.
- It uses only the Somersloops the player placed in the machine: the level is limited to what they allow (2x asked with 2 of 4 slots filled: 1.5x). 1x leaves them in their slots and gives normal output and power. The game applies the change from the next item made, like clock speed.
- Not "no cheats" broken: it can only give less than the Somersloops placed (the player could take them out); nothing is created or moved. A pool of Somersloops moved between machines by the mod was rejected.
- Uninstall (tested 20 Nov 2026): the level is the machine's own saved value, so the machine keeps the last level; taking a Somersloop out and putting it back gives full amplification again. To say on the mod page.

## Live state of conditions (decided 24 Nov 2026)
- The arrow of a condition row (`Condition [value] -> [EVENT]`) turns **green** while the condition is met, white otherwise; it follows the game twice a second. A moment condition (train arrives, recipe changed) flashes green for about a second. Instead of a separate dot: the arrow already means "this triggers that".
- From the server's last check: in multiplayer a client sees white arrows (the checks run on the server; not replicated for now). The HUB's and MAM's world conditions stay white (they are moments).
- The empty Conditions card says so ("The arrow of a condition turns green while it is met").

## Point to a machine (decided 24 Nov 2026)
Two actions that show a machine to every player on the compass and the map, with a ring pulsing on it: the same as the Events Overview's Locate (until the player gets within 8 m of it, or 15 minutes). Triggered again while shown: it counts again from then, with a ping (never hidden by it).
- **How long** (decided 7 Dec 2026): as long as the resource scanner's marks, read from the scanner's own setting (`mRepresentationLifeSpan` of `BP_ResourceScanner`), now that the Events Overview (and its Locate) is in the inventory too. Was 15 minutes; still 15 minutes if the scanner's time cannot be read. Locate and both Point to actions.
- **Point to the machine** (HUB, a world action next to Show message): the machine that triggered the event. With AND (`A and B`): the machine whose event just completed it (decided: not also the machines keeping the other events active, which could be many). Events the world triggers (milestone, research) point nowhere.
- **Point to this machine** (machine action): the listening machine itself. On every machine that has actions of its own; not the HUB, the MAM, Power Storage, signs, lights, splitters, mergers.
- Added with "+ action" on the event's header, AND headers too; no new button.
- Started while the player is already within 8 m (e.g. flipping the machine's own switch): it stays until the player has walked away and come back, or 15 minutes (tested 24 Nov 2026: it vanished at once). Locate too.
- **Icon (24 Nov 2026, second version):** both actions have a dropdown: **Machine icon** (default) or one of the game's own sign icons: Droplet, Radiation, Thumbs up, Thumbs down, Stop, Storage crate, Power, Warning, FICSIT check, Recycle, Trash, Question mark (found by name among the sign icons, then the map stamps; not found: the machine's icon). The game's sign symbols are white: invisible on the compass, which draws its own white circle behind icons, and faint on the map. The mod makes each one **black** (same shape) the first time it is used. The dropdown shows each choice's symbol as a white preview (the machine's own icon for "Machine icon" on machines). Colours were dropped for now: the map draws these marks white (an ore's kind; a beacon's kind did not change it). Colours: a later version.

## Hold vehicles here (decided 26 Nov 2026, GitHub issue #2)
- A truck station action with the on / off switch: **Hold vehicles here**. On: a vehicle that docks at this station stays there: the mod switches its autopilot off (the player can do the same in the vehicle's window, so it is not a cheat). Off: the vehicles waiting at this station get their autopilot back and go on with their route. No list of vehicles is kept (decided 26 Nov 2026): "at this station" = docked there, or within **3 m of the station's parking point** (where the game parks vehicles; stations can stand close together), nobody driving it. Holding and releasing both just look at what is parked there. A vehicle the player stopped by hand on that spot is released too; anywhere else, or driven by a player, it is not.
- Only vehicles on the station's parking spot (within 3 m of it): no area around the station, and not the station's "docked" vehicle by itself (the game can keep it after the truck left: issue #4). Vehicles behind a held one wait on the road for the docking spot (they burn no fuel waiting: in the current game vehicles use fuel per distance).
- Tested 27 Nov 2026: the vehicle is stopped as it reaches the parking spot, before loading / unloading; released, it docks as usual and goes on. Fine (decided): nothing is waited for.
- Example: the destination station's "Filled above 90%" -> DEPOT FULL -> source station Hold vehicles here on; "Filled below 50%" -> DEPOT HAS ROOM -> off.
- Why not the station's power: since the game's new vehicle system (1.2) a truck no longer waits at an unpowered station; its autopilot switch is the only thing that stops it.
- Uninstall, or the station dismantled while holding: the held vehicles keep their autopilot off; switch it on in their window.

## Other mods (decided 27 Nov 2026)
Full rules for mod makers: `docs/MODDING.md`.
- **Naming convention, no dependency:** functions on a building class named `AM_Condition_<Name>` (returns Boolean; no input or one number), `AM_Action_<Name>` (no input, one Boolean = on / off switch, one number, or one enum = a dropdown of its names written as words), `AM_Info_<Name>` (Text / String, the explanation) become conditions and actions in that building's Automation tab, named `<Name>` with underscores as spaces. Found by name, called on the server once a second (conditions) or when the event is triggered (actions).
- **Blueprint library, optional dependency:** AM Trigger Event, AM Get Automation Subsystem (its On Event Triggered), AM Is Event Active.
- The tab appears in the game's windows the mod hooks. A building with a window of its own or none (Road Maker's boom barrier) opens our **Automation window** instead: a dark backdrop, a frame titled AUTOMATION with an X, the building's Automation tab inside; Escape closes it. The other mod decides how players open it (it calls `OpenAutomationWindow` by name, no dependency).
- Not cheats on our side: the other mod's functions decide what happens to its own building.

## Editing an action while its event is active (decided 1 Dec 2026, from GitHub issue #3)
- An action that **sets a state** (Running, Power, clock speed, priority, flow limit, Block, display text, Load mode, Output overflow, Replace fuel, Somersloop amplification, Hold vehicles, another mod's on / off, number or choice action such as Road Maker's barrier Mode), added or changed while its event (and its AND events) is active, **applies at once** on that machine. The event is not triggered again: its other listeners are not touched.
- One-shot actions (delete, flush, show message, play sound, point to, the "or" toggles) and Change recipe (it empties the slots) wait for the event as before.
- Unchanged actions do not run again when something else in the tab is edited.
