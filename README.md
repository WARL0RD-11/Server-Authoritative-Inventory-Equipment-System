# Crater — Server-Authoritative Inventory & Equipment System

**Unreal Engine 5 | C++ | Lyra Starter Game | Gameplay Ability System | Multiplayer**

A replicated, extraction-shooter-style grid inventory and equipment system built by extending Unreal Engine 5's Lyra framework. The project introduces spatial inventory management, world pickups, data-driven equipment, utility abilities, and weapon selection without replacing Lyra's existing inventory, equipment, QuickBar, or Gameplay Ability System (GAS) architecture.

The central engineering decision was to keep **Lyra as the source of truth for item ownership** and introduce a separate layer responsible for spatial layout, player interaction, and equipment routing. Clients submit gameplay intent; the server validates requests and commits authoritative changes.

**Developer:** [Nishant Verma](https://github.com/WARL0RD-11)  
**Portfolio:** [nishantverma11-portfolio.vercel.app](https://nishantverma11-portfolio.vercel.app/) | [LinkedIn](https://www.linkedin.com/in/nishant-verma-bb40b2247/)

<!-- Optional: insert a screenshot or GIF of the inventory showcase here after adding the media to the repository. -->

## Table of Contents

- [Overview](#overview)
- [Technical Highlights](#technical-highlights)
- [System Architecture](#system-architecture)
- [Spatial Inventory](#spatial-inventory)
- [Data-Driven Itemization](#data-driven-itemization)
- [Pickup and Drop Lifecycle](#pickup-and-drop-lifecycle)
- [Equipment and Weapon Routing](#equipment-and-weapon-routing)
- [Gameplay Ability System Integration](#gameplay-ability-system-integration)
- [Multiplayer and Replication](#multiplayer-and-replication)
- [User Interface](#user-interface)
- [Engineering Challenges](#engineering-challenges)
- [Source Structure](#source-structure)
- [Integration Guide](#integration-guide)
- [Validation and Testing](#validation-and-testing)
- [Known Limitations and Future Work](#known-limitations-and-future-work)

## Overview

The project began as an exploration of how a complex gameplay feature should fit into an existing multiplayer framework. Rather than introducing another inventory backend, I built a Tarkov-inspired spatial inventory layer that works with native Lyra item definitions and runtime item instances.

Players can collect items from the world, arrange them in a grid, rotate rectangular items, equip helmets and utility belts, select Lyra weapons, and drop items back into the world. Equipped gear can modify attributes or provide gameplay abilities through GAS.

The architecture separates five responsibilities:

1. **Ownership:** Which item instances belong to a player?
2. **Layout:** Where does each item fit inside the inventory?
3. **Equipment:** Which item is equipped or active?
4. **Gameplay execution:** What effects or abilities does equipped gear provide?
5. **Presentation:** How does the client display state and communicate player intent?

This separation avoids creating a parallel item ownership model and allows the custom systems to cooperate with Lyra instead of competing with it.

## Technical Highlights

| System | Implementation | Engineering focus |
| --- | --- | --- |
| Inventory ownership | `ULyraInventoryManagerComponent` and native item instances | Framework integration, single source of truth |
| Spatial inventory | Replicated rectangular entries, first-fit search, rotation and overlap checks | Algorithms, state modeling |
| Inventory actions | Reliable server RPCs and authoritative internal functions | Network authority, gameplay validation |
| Itemization | Three custom `ULyraInventoryItemFragment` subclasses | Composition, data-driven design |
| Equipment | Helmet and utility slots through Lyra Equipment | Equipment lifecycle, extensibility |
| Weapon routing | Native Lyra QuickBar slot selection and activation | Existing-system integration |
| World pickups | Replicated actors, capacity checks and temporary dropper exclusion | Networked actor lifecycle |
| GAS | Server-only utility abilities, Gameplay Effects and cooldown tags | Ability-driven gameplay |
| Movement attributes | Replicated `MoveSpeed` attribute and delegate-based movement integration | Attribute replication, lifecycle management |
| Grenade | Replicated projectile movement, server-side explosion and multicast FX | Networked gameplay and presentation |
| UI | UMG grid construction, drag-and-drop and RepNotify-driven refresh | Event-driven presentation |

The custom source comprises **44 C++ header and implementation files** (approximately 5,188 lines including comments and whitespace at the time of this write-up).

## System Architecture

```mermaid
flowchart TD
    UI[UMG Grid and Item Widgets]
    PC[Crater Player Controller]
    Grid[CI Grid Component]
    Action[Crater Inventory Action Component]
    Inv[Lyra Inventory Manager]
    Frag[Lyra Item Definitions and Crater Fragments]
    World[Replicated World Pickups]
    Equip[Lyra Equipment Manager]
    Quick[Lyra QuickBar]
    GAS[Gameplay Ability System]
    Move[Character Movement]
    Weapon[Native Lyra Weapon Flow]
    Projectile[Replicated Grenade Projectile]

    UI -->|Player intent| Grid
    UI -->|Equip and drop intent| Action
    PC --> Grid
    PC --> Action
    PC --> Inv
    Grid -->|Reads owned instances| Inv
    Grid -->|Dimensions| Frag
    Action -->|Validates ownership| Inv
    Action -->|Pickup and drop| World
    World -->|Admission| Inv
    World -->|Capacity and placement| Grid
    Action -->|Reads routing fragments| Frag
    Action -->|Gear| Equip
    Action -->|Weapons| Quick
    Equip --> GAS
    GAS --> Move
    GAS --> Projectile
    Quick --> Weapon
    Grid -->|OnGridChanged| UI
```

### Ownership and responsibility boundaries

| Class | Responsibility |
| --- | --- |
| `ULyraInventoryManagerComponent` | Authoritative item ownership and native item instances. |
| `UCI_GridComponent` | Grid coordinates, orientation, capacity, spatial validation and replicated layout. |
| `UCraterInventoryActionComponent` | Server-side coordination of pickup, drop, gear equipping and QuickBar weapon routing. |
| `ULyraEquipmentManagerComponent` | Native equipment instance lifecycle. `UCraterEquipmentManagerComponent` is a thin derived extension point. |
| `ULyraQuickBarComponent` | Weapon slot membership and active-slot selection. |
| `UCraterMovementAttributeComponent` | Bridges GAS movement attribute changes to `UCharacterMovementComponent`. |
| `UCI_GridWidget` / `UCI_ItemWidget` | Rendering and forwarding player input; not authoritative inventory state. |

`ACraterPlayerController` creates the inventory manager and inventory action components as default subobjects. The grid widget locates the grid and action components on its owning controller. The grid itself must be supplied by the project integration; it is not created in the provided controller constructor.

## Spatial Inventory

### Grid representation

The grid defaults to **8 columns × 6 rows**. Each entry references an existing Lyra item instance and stores only its spatial placement:

```cpp
// FCraterInventoryGridEntry — relevant fields
TObjectPtr<ULyraInventoryItemInstance> ItemInstance = nullptr;
int32 X;
int32 Y;
bool bRotated;
```

Item dimensions are obtained from the item's definition fragment, defaulting to 1 × 1 when no custom item data exists. Rotation swaps width and height. The inventory grid therefore represents a spatial view of owned item instances rather than another collection of independently owned items.

### Placement and collision validation

A placement is valid when its dimensions are positive, its origin is non-negative, the rectangle fits within grid boundaries, and it does not overlap another occupied rectangle. During movement or rotation, the moving item is excluded from overlap checks so that it cannot collide with itself.

The overlap test uses inclusive cell bounds and axis-aligned rectangle separation:

```cpp
// From UCI_GridComponent::DoesAreaOverlapExistingItem
const bool bSeparated =
    TestRight < OtherLeft ||
    TestX > OtherRight ||
    TestBottom < OtherTop ||
    TestY > OtherBottom;
```

If the rectangles are not separated on either axis, the candidate placement intersects an existing entry and is rejected.

### First-fit automatic placement

The automatic placement algorithm searches rows from top to bottom and columns from left to right. It searches the entire grid in the item's original orientation first. If no location is available, it repeats the search with the dimensions rotated.

```mermaid
flowchart TD
    A[Incoming owned item] --> B[Search original orientation]
    B --> C{Valid cell found?}
    C -->|Yes| F[Create grid entry]
    C -->|No| D[Search rotated orientation]
    D --> E{Valid cell found?}
    E -->|Yes| F
    E -->|No| G[Reject placement]
    F --> H[Broadcast grid change and request net update]
```

With grid dimensions `W × H` and `N` existing entries, a placement check is `O(N)`, while a complete first-fit search is `O(W × H × N)` in the worst case, assuming constant-time dimension retrieval. This is a straightforward trade-off for a small grid. It avoids the maintenance cost of an additional occupancy structure, although a larger inventory could benefit from an occupancy matrix or row bitmasks.

### Reconciliation

`RefreshFromInventory()` removes stale grid entries whose item instances are no longer owned by the Lyra inventory and attempts to auto-place owned instances that are missing from the grid. Valid existing positions are preserved. Items for which no placement exists are not automatically removed from Lyra by this routine.

## Data-Driven Itemization

Instead of hardcoding individual item behavior in the action component, the system extends Lyra's item-fragment model.

| Fragment | Configurable properties |
| --- | --- |
| `UCraterInventoryFragment_ItemData` | Display name, grid dimensions, maximum stack metadata, inventory icon, world mesh, pickup actor class. |
| `UCIF_EquippableItem` | Equipment slot (`Helmet` or `Utility`) and Lyra equipment definition. |
| `UCIF_QuickBarWeapon` | Preferred QuickBar slot, activation after equip, occupied-slot replacement policy. |

A Lyra item definition can combine spatial metadata with the fragment describing how it should be equipped. The action component checks for a QuickBar weapon fragment before checking the standard equippable fragment.

Examples of the intended content configuration:

| Item | Routing | Gameplay behavior |
| --- | --- | --- |
| Helmet | Equipment / Helmet slot | Visual equipment and movement-speed effect |
| Grenade belt | Equipment / Utility slot | Grants grenade-throwing ability |
| Healing belt | Equipment / Utility slot | Grants healing ability with cooldown |
| Pistol, rifle, shotgun | QuickBar | Native Lyra weapon activation and firing flow |

The actual equipment definitions, ability sets, input bindings and visual assets are authored in the Lyra project; they are not included in the custom C++ export. `MaxStackCount` is exposed as item metadata, not a claim that custom stack splitting or merging has been implemented.

## Pickup and Drop Lifecycle

### World pickup

`ACraterWorldPickup` is a replicated actor containing an item definition, stack count, collision sphere, mesh and consumed state. It supports interaction through a focused trace and optional server-side overlap pickup.

Before granting an item, the server checks the pickup state, receiving pawn, item definition, stack quantity, distance and temporary ignore window. When a grid component exists, it also checks whether the definition can fit in the grid.

```mermaid
sequenceDiagram
    participant C as Owning Client
    participant A as Inventory Action (Server)
    participant P as World Pickup (Server)
    participant G as Grid (Server)
    participant L as Lyra Inventory (Server)
    C->>A: ServerTryPickupWorldItem(Pickup)
    A->>P: Validate pawn and distance
    A->>P: TryGiveToPawn
    P->>P: Validate pickup state and eligibility
    P->>G: CanAutoPlaceDefinition (if present)
    alt Invalid or insufficient space
        P-->>A: Reject
    else Eligible
        P->>L: AddItemDefinition
        L-->>P: Item instance
        P->>G: HandleItemAdded (if present)
        G-->>C: Replicated grid state
        P->>P: Mark consumed and destroy
    end
```

The diagram shows the successful grant path. An unsuccessful native inventory grant returns before the pickup is consumed. A post-grant placement failure currently has no rollback, which is identified under known limitations.

### Dropping an item

The authoritative drop path validates ownership and the item definition, clears equipment and QuickBar references where applicable, constructs a world transform and creates a pickup using deferred actor spawning. It then removes the corresponding grid entry and native inventory instance.

The dropped pickup temporarily ignores the dropping pawn to prevent immediate reacquisition. The drop transform can trace toward the ground, and item fragments can specify a custom pickup actor class.

A world pickup's replicated item definition drives its visual mesh, while its consumed state controls visibility and collision.

## Equipment and Weapon Routing

### Standard gear

Helmet and utility gear are routed through Lyra's equipment manager. The custom action component validates item ownership, fragment type, slot and equipment definition. It clears existing gear in the target slot before equipping the new definition, stores the resulting equipment instance on the server, and replicates the corresponding equipped-item reference.

Equipment remains linked to an owned item rather than becoming a second independently owned inventory object. Re-equipping the same item in the same slot is treated as a successful no-op.

### Native Lyra weapons

An important issue appeared during implementation: treating a Lyra weapon like ordinary gear could make a rifle appear equipped while the native firing and stat-tracking flow still treated the pistol as active.

The solution was to introduce a separate `UCIF_QuickBarWeapon` fragment and route weapons through `ULyraQuickBarComponent`.

```mermaid
flowchart TD
    A[Equip owned item] --> B{QuickBar weapon fragment?}
    B -->|Yes| C{Already slotted?}
    C -->|Yes| D[Activate existing slot if configured]
    C -->|No| E[Choose slot]
    E --> F{Slot available or replacement allowed?}
    F -->|No| X[Reject]
    F -->|Yes| G[Add native item to QuickBar]
    G --> D
    B -->|No| H{Equippable fragment and valid slot?}
    H -->|No| X
    H -->|Yes| I[Clear old equipment and equip native definition]
```

Slot selection prefers an empty configured slot, then any free slot, and finally the configured occupied slot if replacement is allowed. Replacing a QuickBar entry does not remove the previous item from the inventory. Activation is delegated to Lyra's `SetActiveSlotIndex()`.

This preserves the native ownership boundary between inventory, equipment and active weapons rather than introducing a custom firing or ammunition model.

## Gameplay Ability System Integration

### Helmet: replicated movement attribute

`UCraterMovementSet` defines a replicated `MoveSpeed` attribute with a default of 600 cm/s and a clamp of 150–2,000 cm/s. `UGE_CraterHelmetSpeedBoost` applies an infinite multiplicative modifier of 1.2.

The attribute is connected to character movement through `UCraterMovementAttributeComponent`:

```mermaid
flowchart LR
    A[Equipment ability-set configuration] --> B[Helmet speed Gameplay Effect]
    B --> C[Crater MoveSpeed AttributeSet]
    C -->|Attribute-change delegate| D[Movement Attribute Component]
    D --> E[CharacterMovement MaxWalkSpeed]
```

The movement component searches for the Ability System Component on the actor, pawn-associated PlayerState, or controller. It can create the movement AttributeSet if missing, initialize its base value from the current walk speed on authority, and bind to attribute-change notifications. Initialization is retried until dependencies exist; component ticking is then disabled. The delegate is removed during `EndPlay()`.

The custom attribute replicates through `DOREPLIFETIME_CONDITION_NOTIFY` and `GAMEPLAYATTRIBUTE_REPNOTIFY`. The movement bridge applies the updated value with clamping, rather than polling the attribute each frame after initialization.

### Utility belts

Both abilities derive from Lyra's gameplay ability base, use `InstancedPerActor`, activate on input, and execute with `ServerOnly` network execution policy. In the showcased setup, the belts share the utility input (`G`), with the equipped ability set determining the action.

| Ability | Implementation |
| --- | --- |
| `UGA_CraterThrowGrenade` | Validates authority, commits the ability, computes an aimed throw transform and spawns a replicated grenade actor. |
| `UGA_CraterUseHealingBelt` | Commits the ability, applies an instant healing effect through Lyra's HealthSet and applies a tagged cooldown through GAS. |

The healing effect adds 35 to Lyra's healing attribute. The cooldown effect defaults to 10 seconds and the ability dynamically grants `Cooldown.Crater.HealingBelt`. The gameplay tag must be registered in project configuration. The healing ability defaults to remaining active until input release.

The grenade actor uses projectile movement and a server-controlled explosion lifecycle, including radial impulses, optional radial damage, and multicast Niagara/audio presentation. Damage is disabled by default (`ExplosionDamage = 0`), so the default behavior should not be described as a damaging grenade without additional tuning.

## Multiplayer and Replication

The implementation follows a client-intent/server-execution model. Public request methods may execute directly on authority or dispatch reliable server RPCs when called by a client. Authoritative internal methods then validate the relevant state before applying changes.

```mermaid
sequenceDiagram
    participant UI as Client Widget
    participant GC as Client Grid Component
    participant GS as Server Grid Component
    UI->>GC: RequestMoveItem(Item, X, Y)
    GC->>GS: ServerMoveItem
    GS->>GS: Check authority and item ownership
    GS->>GS: Validate bounds and overlap
    alt Valid placement
        GS->>GS: Update entry and MarkGridChanged
        GS-->>GC: Replicate GridEntries
        GC->>UI: OnRep_GridEntries / OnGridChanged
        UI->>UI: RebuildGrid
    else Rejected
        Note over GS,UI: No placement mutation; no explicit rejection response in current API
    end
```

### Replicated state

| State | Replication mechanism |
| --- | --- |
| Grid layout | `GridEntries` array with `ReplicatedUsing=OnRep_GridEntries` |
| Equipped gear | `EquippedHelmetItem` and `EquippedUtilityItem` with `OnRep_EquippedItems` |
| World pickup | Replicated item definition, stack count, consumed state and movement |
| Movement speed | GAS attribute RepNotify with `REPNOTIFY_Always` |
| Grenade | Replicated movement and explosion state; multicast explosion presentation |
| Native inventory and weapon state | Delegated to the corresponding Lyra components |

Grid updates broadcast on the authority immediately and on receiving clients through RepNotify. The grid component is non-ticking; changes are driven by gameplay requests and explicit reconciliation. Equipped-item RepNotify currently logs the updated references; it is not a dedicated equipment UI refresh delegate.

Server validation includes ownership checks for move, drop and equip operations, grid capacity and overlap checks, pickup eligibility and range, valid equipment fragments and QuickBar slot policy. Rotation currently checks grid membership and placement rather than independently revalidating native ownership.

The public client request returning `true` indicates that the RPC was dispatched, not that the server accepted the operation. This distinction matters for responsive UI and error reporting.

## User Interface

The UMG layer uses `UCI_GridWidget`, `UCI_ItemWidget` and `UCI_DragDropOperation`. The grid builds a canvas of cells and positions item widgets using grid coordinates and dimensions. The item widget resolves its display name and optional icon from the item definition, and passes the native item instance in drag-and-drop operations.

| Input | Action |
| --- | --- |
| Left mouse button / drag | Select and reposition an item |
| Middle mouse button | Rotate the clicked item |
| `R` | Rotate the selected item while the grid has focus |
| Right mouse button | Request equip |
| Shift + right mouse button | Request drop |
| `G` | Use the equipped utility ability in the showcase configuration |

The drop handler converts the screen-space pointer position into local widget coordinates, divides by the configured cell size and floors each coordinate to determine the target cell. The server remains responsible for validating the resulting placement.

The UI subscribes to `OnGridChanged` when constructed and removes its delegate binding when destroyed. The current approach rebuilds the grid and item widgets on each change rather than updating only the affected entries.

## Engineering Challenges

### Extending a framework instead of replacing it

The initial approach involved integrating a third-party inventory plugin from Fab. Its copy of Epic's GameplayMessageTypes conflicted with Lyra's existing implementation through header collisions. Rather than maintaining two competing versions of shared framework types, I replaced the attempted plugin integration with a lightweight custom spatial inventory layer.

### Identifying the correct owner of weapon state

The visible equipment and active weapon could become inconsistent when weapon items were routed as generic gear. Introducing a dedicated QuickBar fragment resolved the architectural mismatch by delegating weapon activation to the subsystem already responsible for it.

### Synchronizing gameplay state without coupling it to presentation

A local UMG operation does not grant an item, change ownership or equip a weapon directly. It submits a request to the appropriate component. Server-side state changes then replicate back to the client, where the grid's notification triggers presentation updates. This keeps the layout widget independent from the implementation of native inventory ownership.

### Handling late availability of GAS dependencies

The movement bridge cannot assume that the Ability System Component is available when its own `BeginPlay()` executes. It retries initialization until the required components are present, binds the delegate once, and disables ticking afterward. This avoids persistent per-frame polling in the initialized state.

## Source Structure

The source paths below correspond to the custom `CraterHW` namespace/directory used in C++ includes. The export contains the contents of this directory rather than a complete Lyra project.

```text
CraterHW/
├── Abilities/
│   ├── GA_CraterThrowGrenade.{h,cpp}
│   └── GA_CraterUseHealingBelt.{h,cpp}
├── Attributes/
│   ├── CraterMovementSet.{h,cpp}
│   └── CraterMovementAttributeComponent.{h,cpp}
├── Controller/
│   └── CraterPlayerController.{h,cpp}
├── Effects/
│   ├── GE_CraterHelmetSpeedBoost.{h,cpp}
│   ├── GE_CraterHealingBeltHeal.{h,cpp}
│   └── GE_CraterHealingBeltCooldown.{h,cpp}
├── Inventory/
│   ├── Component/
│   │   ├── CraterInventoryActionComponent.{h,cpp}
│   │   └── CraterEquipmentManagerComponent.{h,cpp}
│   ├── Fragment/
│   │   ├── CIF_EquippableItem.{h,cpp}
│   │   └── CIF_QuickBarWeapon.{h,cpp}
│   ├── Type/CraterInventoryTypes.{h,cpp}
│   ├── CraterInventoryFragment_ItemData.{h,cpp}
│   └── InventoryLog.{h,cpp}
├── Pickups/
│   └── CraterWorldPickup.{h,cpp}
├── Projectiles/
│   └── CraterGrenadeProjectile.{h,cpp}
└── UI/
    ├── Component/CI_GridComponent.{h,cpp}
    ├── GridType/CraterInventoryGridTypes.{h,cpp}
    ├── Operation/CI_DragDropOperation.{h,cpp}
    └── Widgets/
        ├── CI_GridWidget.{h,cpp}
        └── CI_ItemWidget.{h,cpp}
```

## Integration Guide

This is a source-level portfolio showcase, not a standalone Unreal plugin or an independently buildable game. The custom code uses `LYRAGAME_API` and `CraterHW/...` include paths, and depends on native Lyra classes. An appropriate UE5 Lyra project, its assets, gameplay configuration and compatible engine/toolchain are required.

The following is an integration checklist derived from the source; it is not a verified clean-install procedure.

1. Obtain a compatible Lyra Starter Game project through Epic Games and back it up or work on a separate branch.
2. Integrate the custom files under the LyraGame module, preserving the `CraterHW` include path. Review module dependencies for GAS, Gameplay Tags, UMG and Niagara against the target Lyra version.
3. Configure a controller with the Lyra Inventory Manager, Crater Inventory Action, Crater Grid and native QuickBar components. Avoid creating duplicate instances if Lyra or the experience configuration already supplies them.
4. Ensure the controlled pawn has a Lyra Equipment Manager and the Crater Movement Attribute Component, and that the expected ASC and native health set are available.
5. Create or extend Lyra item definitions with the relevant Crater item fragments, dimensions, equipment definitions, icons and world meshes.
6. Configure equipment definitions and Lyra ability sets to grant the appropriate effects and abilities. Configure native Lyra weapon definitions for QuickBar-driven equipment and weapon activation.
7. Register `Cooldown.Crater.HealingBelt` in the project's Gameplay Tags configuration and bind utility input through the appropriate Lyra input/ability configuration.
8. Create an inventory widget from `UCI_GridWidget` and an item widget from `UCI_ItemWidget`; configure the widget presentation and opening/closing behavior. Supply replicated world pickup definitions and grenade presentation assets.
9. Compile in the target project, verify module and asset references, then test the flows in multiplayer PIE.

The export does not contain the `.uproject`, module build rules, Blueprint assets, input mappings or tag configuration, so an exact engine version and drop-in build instructions are not specified here.

## Validation and Testing

The source implements the operations described above. The following is a recommended regression matrix; it is **not** a claim that every test has passed. Use a listen server and two clients, followed by dedicated-server testing where available.

| Scenario | Expected behavior |
| --- | --- |
| Move an owned item to an empty rectangle | Server updates coordinates; owning client receives the layout. |
| Move outside the grid or onto another item | Placement rejected; previous location preserved. |
| Rotate an item at a boundary | Rotation succeeds only when the new dimensions fit. |
| Pickup when only rotated placement fits | Item placed using the rotated orientation. |
| Pickup when grid is full | Item grant rejected before ownership changes, when a grid component is present. |
| Two players attempt the same pickup | Only one successful grant; consumed actor cannot be picked up again. |
| Submit a foreign item reference for move or equip | Server ownership validation rejects the request. |
| Equip a helmet, then remove it | Configured equipment effect and visual lifecycle behave correctly; movement speed returns to its expected value. |
| Replace grenade belt with healing belt | Native equipment lifecycle removes the old granted ability and grants the new one, if configured accordingly. |
| Activate healing repeatedly | Configured cooldown blocks activation until expiration. |
| Select a different QuickBar weapon | Native active weapon, firing, ammo and stat tracking remain consistent. |
| Drop an equipped or slotted item | Equipment/QuickBar references are cleared and the world pickup appears. |
| Simulate latency or packet loss | Authoritative state converges without UI claiming an unconfirmed mutation succeeded. |
| Repeated auto-placement or failed drop | Verify duplicate-entry prevention and failure recovery; current code needs hardening. |

## Known Limitations and Future Work

This implementation is a technical prototype. Its next engineering milestone would focus on stronger invariants and failure recovery rather than expanding the number of item types.

| Area | Current limitation / planned improvement |
| --- | --- |
| Grid consistency | `AutoPlaceItem_Internal()` appends an entry without checking if that item already has one. Make insertion idempotent and enforce one entry per item. |
| Pickup atomicity | The return value of post-grant `HandleItemAdded()` is not checked. Roll back native admission or reserve placement before committing the grant. |
| Drop failure recovery | Equipment and QuickBar state may be cleared before pickup spawning succeeds. Introduce a staged commit or rollback path. |
| Stack and instance preservation | Drop currently spawns a stack count of one using the definition; preserve quantity and applicable per-instance runtime state. Custom stack split/merge is not implemented. |
| Pickup validation | Action and pickup code use different range defaults (400 and 180 cm); centralize the authoritative rule. Focused interaction also merits explicit server-side visibility validation. |
| Request acknowledgment | Reliable RPC dispatch does not report authoritative acceptance to the requesting UI. Add result events and rejection reasons. |
| Ownership invariants | Revalidate native inventory membership on rotation and other mutation paths, and reconcile external native inventory changes consistently. |
| Replication efficiency | The grid uses a normal replicated array; evaluate `FFastArraySerializer` for larger inventories or frequent edits, based on profiling. |
| UI efficiency | Grid changes reconstruct widgets and icons can load synchronously. Consider incremental updates and asynchronous/cached asset loading. |
| Lifecycle robustness | Verify movement attribute registration and rebinding across possession changes, respawns and ASC replacement. |
| Debug operations | Restrict testing RPCs and debug functionality for production builds. |
| Automated coverage | Add placement unit tests, multiplayer functional tests and regression scenarios for equipment and inventory consistency. |

Client-side prediction, reconciliation, persistence, nested containers, inventory trading and custom stack management are not claimed features of this implementation.

## Engineering Takeaway

The most valuable part of this project was understanding the ownership boundaries inside Lyra. An inventory UI should not become a second inventory backend. Equipping a weapon should not bypass the system responsible for active weapons. A gameplay attribute should not require constant UI or movement polling to remain synchronized.

By extending the existing item definitions, routing equipment through native subsystems, and isolating spatial layout from authoritative ownership, the project demonstrates how to add substantial gameplay functionality while preserving an established framework's responsibilities.

## Attribution and Source Scope

Developed by **Nishant Verma** as a gameplay systems engineering project. Unreal Engine, Lyra Starter Game and their associated framework classes and assets are provided by Epic Games. This showcase focuses on the custom Crater implementation; it does not redistribute the full Lyra project or its assets. Refer to Epic's applicable terms for use and distribution of Lyra and Unreal Engine content. A license for the custom source should be selected by the repository owner before distribution.
