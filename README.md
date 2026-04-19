# NeuralNative
### Pure C++ Plug-and-Play AI Framework for Unreal Engine 5.5 – 5.7
**By Iron Will Interactive | Author: Asterisk | v1.0.0**

---

## Table of Contents 🤖

- [What Is NeuralNative?](#what-is-neuralnative)
- [Install](#install)
- [5-Minute Quick Start](#5-minute-quick-start)
- [How the AI Finds Your Player](#how-the-ai-finds-your-player)
- [Target Filter Reference](#target-filter-reference)
- [Config Asset Reference (UNeuralNativeConfig)](#config-asset-reference-uneuralnativeconfig)
- [State Machine](#state-machine)
- [Blueprint Integration](#blueprint-integration)
- [C++ Extension](#c-extension)
- [Native Gameplay Tags Reference](#native-gameplay-tags-reference)
- [Multi-Target Games (Multiplayer, Co-op)](#multi-target-games-multiplayer-co-op)
- [Performance Notes](#performance-notes)
- [Credits](#credits)


## What Is NeuralNative?

NeuralNative is a **zero-asset, plug-and-play AI framework** that replaces Behavior Trees, Blackboards, and EQS with a single C++ Actor Component. Drop it on any Character or Pawn, set one tag on your player, and your NPC is alive — patrolling, perceiving, engaging, strafing, retreating, and searching — with no editor setup, no asset pipeline, and no compile-time changes to your existing classes.

It is designed to be fully **extended in both Blueprint and C++**, with every system, property, and decision hook exposed via clean UE5 macros.

---

## Install

```
YourProject/
  Plugins/
    NeuralNative/          ← drop the entire folder here within your projects /Plugins Folder
      NeuralNative.uplugin
      Source/
        NeuralNative/
          ...
```

1. Copy the `NeuralNative` folder into your project's `/Plugins` directory.
2. Regenerate project files (right-click `.uproject` → *Generate Visual Studio project files*).
3. Build and launch. The plugin auto-registers all Gameplay Tags and configs.
4. **Done.** No `DefaultGameplayTags.ini` edits required.

---

## 5-Minute Quick Start

### Step 1 — Tag Your Player
Select your Player Character in the viewport or Blueprint.  
In the **Details** panel → **Actor** → **Tags** → add and type `PlayerCharacter`.

That's the default tag NeuralNative searches for. You can change it to anything later on.

### Step 2 — Add the Brain to Your NPC
Open your NPC Blueprint (Character or Pawn).  
In the **Components** panel → click **Add** → search `NeuralNative Brain` → add it.

### Step 3 — Optional: Create a Config Asset
Right-click in Content Browser → **Miscellaneous** → **Data Asset** → select `NeuralNativeConfig`.  
Assign it to the Brain Component's **Config** slot in the Details panel.

**That's it.** Run the game. Your NPC will patrol, detect your player, engage, and strafe.

### Issues and Fixes
In Some Cases you may need to add a parent begin play node after you begin play in The NPC's blueprint Graph to take full effect.
---

## How the AI Finds Your Player

NeuralNative finds targets through **three parallel systems** that all run simultaneously:

| System | How it works | When to rely on it |
|---|---|---|
| **AI Perception** (Sight/Hearing/Damage) | UE5 perception stimuli, fires on detection events | Best for realistic, performant sensing |
| **Active Sphere Scan** | Periodic overlap sphere + LoS trace | Catches players without `UAIPerceptionStimuliSource` |
| **Memory System** | Persists & scores known actors between frames | Handles lost sight, searching, multi-target priority |

### Setting Your Player Tag

**In the Config Asset (`TargetFilter` section):**
```
Target Detection
  └ Actor Tags To Target
      [0] TagName = PlayerCharacter   ← change this to YOUR tag
          Threat Weight Multiplier = 1.0
          Enabled = true
```

**Or per-instance on the Brain Component:**
```
Target Detection
  └ Override Target Filter = true
  └ Instance Target Filter
      └ Actor Tags To Target
          [0] TagName = MyPlayer_Tag
```

**Or at runtime in Blueprint:**
```blueprint
NeuralNativeBrain → Set Target Actor Tag (Replace All)
  TagName: "MyPlayer_Tag"
  ThreatWeight: 1.0
```

**Or at runtime in C++:**
```cpp
BrainComp->SetTargetActorTag(FName("MyPlayer_Tag"), 1.0f);
// Or add alongside existing filters:
BrainComp->AddTargetActorTag(FName("Vehicle"), 0.8f);
```

---

## Target Filter Reference

The `FNeuralTargetFilter` struct is the complete targeting ruleset. Every field is editable in the Details panel.

### Actor Tag Filters (most common)
List of Actor Tags that qualify a target. Match any tag → valid target.
- Set tags on your player via Details → Actor → Tags
- Default: `PlayerCharacter`
- Add as many tags as you like: `"Vehicle"`, `"Boss"`, `"Turret"`
- Each has its own **Threat Weight Multiplier** — higher weight = higher priority

### Class Name Filters
Match targets by class name (partial, case-insensitive).
- `"BP_PlayerCharacter"` matches `"BP_PlayerCharacter_C"`
- `"PlayerChar"` matches `"BP_PlayerCharacter_C"` (partial match)
- Leave empty to skip

### Gameplay Tag Filters
Match targets that have a specific Gameplay Tag on:
- Their `IGameplayTagAssetInterface`
- Their `UNeuralNativeBrainComponent`

### Other Filter Options
| Property | Default | Description |
|---|---|---|
| `MatchMode` | Match Any | OR vs AND across enabled filters |
| `bRequireLiving` | false | Only target actors with HP > 0 (requires INeuralNativeInterface) |
| `bOnlyTargetHostileTeams` | true | Skip same-team actors |
| `MaxAcquisitionDistance` | 0 (unlimited) | Hard cap on target search range |
| `bEnableActiveScan` | true | Sphere scan to find players without perception stimuli |
| `ActiveScanInterval` | 0.5s | How often the scan runs |
| `ActiveScanRadius` | 2500 | Scan sphere radius |
| `ExcludedActorTags` | empty | Tags that veto a candidate regardless of matches |
| `IgnoredActors` | empty | Specific actors to never target |

---

## Config Asset Reference (`UNeuralNativeConfig`)

Create one per NPC archetype. Assign in the Brain Component's **Config** slot.

### Identity
| Property | Description |
|---|---|
| `ArchetypeTags` | Gameplay Tags defining this NPC's role (e.g. `AI.Archetype.Skirmisher`) |
| `TeamTag` | `AI.Team.Friendly`, `AI.Team.Hostile`, or `AI.Team.Neutral` |
| `DesignatorName` | Debug label shown in viewport |

### Sight Profile
| Property | Default | Description |
|---|---|---|
| `SightRadius` | 2000 | Detection range |
| `LoseSightRadius` | 2500 | Range at which AI stops tracking |
| `PeripheralVisionHalfAngle` | 70° | Half-angle of vision cone |
| `MaxAge` | 8s | How long a stimuli stays valid |
| `bDetectEnemies/Neutrals/Friendlies` | true/false/false | Who triggers the sense |

### Movement Profile
| Property | Default | Description |
|---|---|---|
| `PatrolSpeed` | 250 | Walk speed while patrolling |
| `CombatSpeed` | 450 | Run speed while engaging |
| `SprintSpeed` | 600 | Max speed while retreating/flanking |
| `PreferredEngageDistance` | 600 | Preferred attack range |
| `MinEngageDistance` | 200 | Triggers retreat if too close |
| `OrbitRadius` | 500 | Strafe orbit radius |
| `StrafeChance` | 0.35 | 0-1 probability of strafing vs. advancing |
| `OrbitDirectionFlipChance` | 0.2 | 0-1 probability of orbit direction flip |

### Decision Profile
| Property | Default | Description |
|---|---|---|
| `DecisionFrequency` | 0.1s | How often high-level logic runs |
| `TacticalUpdateFrequency` | 0.25s | How often probe clusters run |
| `TacticalProbeCount` | 12 | Number of probes per update |
| `MemoryDuration` | 15s | How long the AI remembers actors |
| `SearchDuration` | 10s | How long AI searches before giving up |

### Health Profile
| Property | Default | Description |
|---|---|---|
| `LowHealthThreshold` | 0.25 | HP% that fires OnLowHealth |
| `EnrageThreshold` | 0.15 | HP% that triggers Enrage |
| `bRetreatOnLowHealth` | true | Auto-retreat at low HP |
| `bEnrageOnCritical` | false | Speed/damage boost at enrage threshold |

---

## State Machine

```
Idle ──────────────────────────────────────► Patrolling
  │                                                │
  │   (perception / scan detects target)           │
  ▼                                                ▼
Alerted ─────────────────────────────────► Investigating
  │
  │   (target confirmed)
  ├──► Engaging (advance, close range)
  │       │
  │       ├──► Strafing (orbit, skirmisher)
  │       ├──► Suppressed (find cover)
  │       └──► Retreating (low HP / min range)
  │
  └──► Searching (target lost)
          │
          └──► Patrolling / Idle (search expires)
```

All transitions are blueprint-overridable and fire `OnStateChanged`.

---

## Blueprint Integration

### Available Delegates (wire in NPC Blueprint optionally)
```
OnStateChanged(OldState, NewState)
OnTargetAcquired(Target)
OnTargetLost(LastTarget)
OnLowHealth(HealthPercent)
OnSenseEvent(SenseResult)
OnPatrolPointReached(PatrolIndex)
OnEnraged()
```

### Key Blueprint-Callable Functions
```
SetNeuralState(NewState)
ForceSetTarget(Actor)
ForceRetreat([optional location])
ForceInvestigate(Location)
BroadcastSquadAlert(ThreatActor)
NotifyTookDamage(Amount, Instigator)
AddNeuralTag / RemoveNeuralTag / HasTag
AddTargetActorTag(Name, Weight)
RemoveTargetActorTag(Name)
SetTargetActorTag(Name, Weight)     ← replaces all existing tag filters
AddTargetClassName(Name, Weight)
AddTargetGameplayTag(Tag, Weight)
AddIgnoredActor(Actor)
WouldTargetActor(Actor)            ← returns bool (great for pre-checks)
ForceScanForTargets()
GetCurrentTarget()
GetLastKnownTargetLocation()
HasLineOfSightToTarget()
GetOwnerHealthPercent()
GetAllValidTargets()               ← Array/List of all current valid targets
GetAllMemoryActors()
GetActiveTargetFilter()
GetBestTacticalProbe()
GetNeuralState()
GetAllTags()
```

---

## C++ Extension

### Subclassing the Brain

```cpp
// MyNPCBrain.h
#pragma once
#include "NeuralNativeBrainComponent.h"
#include "MyNPCBrain.generated.h"

UCLASS()
class UMyNPCBrain : public UNeuralNativeBrainComponent
{
    GENERATED_BODY()
protected:
    virtual void OnStateEntered_Implementation(ENeuralState NewState) override;
    virtual void OnDecisionTick_Implementation(float DeltaTime) override;
    virtual void ScoreTacticalProbe_Implementation(FNeuralTacticalProbe& Probe, AActor* Threat) override;
};

// MyNPCBrain.cpp
void UMyNPCBrain::OnStateEntered_Implementation(ENeuralState NewState)
{
    Super::OnStateEntered_Implementation(NewState);
    if (NewState == ENeuralState::Engaging)
    {
        // Play combat bark, trigger anim montage, etc.
    }
}

void UMyNPCBrain::ScoreTacticalProbe_Implementation(FNeuralTacticalProbe& Probe, AActor* Threat)
{
    // Add extra score for probes near allies
    Probe.Score += MyCountAlliesNearLocation(Probe.WorldLocation) * 5.f;
}
```

### Implementing INeuralNativeInterface on your Character

```cpp
// MyCharacter.h
#include "NeuralNativeInterface.h"

class AMyCharacter : public ACharacter, public INeuralNativeInterface
{
    GENERATED_BODY()

    virtual float GetCurrentHealth_Implementation() const override { return HealthComponent->GetHealth(); }
    virtual float GetMaxHealth_Implementation()     const override { return HealthComponent->GetMaxHealth(); }
    virtual float GetHealthPercent_Implementation() const override { return HealthComponent->GetHealthPercent(); }
};
```

### Using the Tactical Library

```cpp
#include "NeuralNativeTacticalLib.h"

// Find a cover point
FVector CoverPoint;
if (UNeuralNativeTacticalLib::FindRetreatPoint(this, MyLoc, ThreatLoc, 800.f, 8, CoverPoint))
{
    NeuralController->NeuralMoveTo(CoverPoint);
}

// Check line of sight
bool bCanSee = UNeuralNativeTacticalLib::NeuralLoSCheck(this, EyeLocation, TargetEyeLocation);
```

---

## Native Gameplay Tags Reference

All tags auto-register at startup. Use in C++ as `NeuralTag_Archetype_Stealth` etc.

| Tag String | Use |
|---|---|
| `AI.Archetype.Skirmisher` | Mobile flanker, strafe-heavy |
| `AI.Archetype.Bulwark` | Frontline tank |
| `AI.Archetype.Sniper` | Long-range, hold position |
| `AI.Archetype.Brawler` | Rush-down melee |
| `AI.Archetype.Support` | Healer / buffer |
| `AI.Archetype.Stealth` | Ambush AI |
| `AI.Archetype.Boss` | Full ability set |
| `AI.Status.Alert` | AI is aware |
| `AI.Status.Suppressed` | AI is pinned |
| `AI.Status.Enraged` | HP critical |
| `AI.Status.Dead` | AI is dead |
| `AI.Combat.Strafing` | Currently strafing |
| `AI.Combat.Advancing` | Moving toward target |
| `AI.Combat.Retreating` | Fleeing |
| `AI.Combat.TakingCover` | In cover state |
| `AI.Team.Friendly` | Friendly team |
| `AI.Team.Hostile` | Hostile team |
| `AI.Event.TargetAcquired` | Fired when target found |
| `AI.Event.TargetLost` | Fired when target lost |
| `AI.Event.LowHealth` | Fired at low HP threshold |
| `AI.Event.SquadAlert` | Squad-wide alert sent |

---

## Multi-Target Games (Multiplayer, Co-op)

NeuralNative handles multiple players automatically. The memory system stores **all** valid actors and selects the highest-priority target. To support multiple players:

1. Add the tag (e.g. `PlayerCharacter`) to every player.
2. The AI will track all of them and focus on the highest threat score.
3. Use `GetAllValidTargets()` in Blueprint to get the full threat list for AoE abilities.

For team games, set `bOnlyTargetHostileTeams = true` and implement `IGenericTeamAgentInterface` on your controllers (or rely on NeuralNative's built-in team tags).

---

## Performance Notes

| System | Cost | Notes |
|---|---|---|
| Decision tick | Very low | Runs at 0.1s interval by default |
| Tactical probes | Low | 12 probes @ 0.25s = ~48 traces/s per NPC |
| Active scan | Moderate | Sphere overlap + LoS traces; disable if using stimuli sources |
| Orbit strafe | Very low | Pure math, no physics |
| Memory cleanup | Negligible | Runs at 1s interval |

For 50+ NPCs, increase `DecisionFrequency` to 0.2s and disable `bEnableActiveScan` (rely on `UAIPerceptionStimuliSource` on your player instead).

---

## Credits

**NeuralNative v1.0.0**  
Iron Will Interactive | Author: Asterisk  

Inspired by:
- [SenseSystem by Sn-a-ke](https://github.com/Sn-a-ke/SenseSystem) — multi-sense detection architecture
- Unreal Engine 5 AI documentation (5.5–5.7)
- UE5 StateTree, SmartObjects, EQS, Behavior Tree's, Blackboards and MassAI research

---

*UE5.5 · UE5.6 · UE5.7 compatible*
