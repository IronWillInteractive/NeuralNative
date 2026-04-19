// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeTags.h
// Native Gameplay Tag declarations for the NeuralNative AI hierarchy.
// All tags declared here are registered at startup — no DefaultGameplayTags.ini required.
//
// USAGE (C++):
//   #include "NeuralNativeTags.h"
//   if (MyComp->HasTag(NeuralNativeTags::Archetype_Ranged)) { ... }
//
// USAGE (Blueprint):
//   Use the tag picker in any UPROPERTY(EditAnywhere) FGameplayTag field.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

// ─────────────────────────────────────────────────────────────────────────────
//  AI ARCHETYPE — Defines the NPC's combat role / personality shape
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Skirmisher)   // Mobile flanker, strafe-heavy
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Bulwark)      // Frontline tank, suppresses  
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Sniper)       // Long-range, finds cover, holds position
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Brawler)      // Close quarters, charges player
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Support)      // Healer / buffer, stays behind allies
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Stealth)      // Waits for flanks, ambush AI
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Drone)        // Non-combat / civilian NPC
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Archetype_Boss)         // Special: full ability set

// ─────────────────────────────────────────────────────────────────────────────
//  AI STATUS — Runtime feeling / condition of the NPC this moment
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Alert)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Suppressed)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Enraged)         // e.g. HP < 20% threshold
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Staggered)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Blinded)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Status_Dead)

// ─────────────────────────────────────────────────────────────────────────────
//  AI COMBAT MANEUVER — What movement style is currently executing
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Combat_Strafing)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Combat_Advancing)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Combat_Retreating)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Combat_TakingCover)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Combat_Flanking)

// ─────────────────────────────────────────────────────────────────────────────
//  AI SENSE — Which sense is currently firing
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Sense_Sight)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Sense_Hearing)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Sense_Damage)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Sense_Touch)

// ─────────────────────────────────────────────────────────────────────────────
//  AI TEAM — Team affiliation tags
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Team_Friendly)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Team_Hostile)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Team_Neutral)

// ─────────────────────────────────────────────────────────────────────────────
//  EVENTS — Sent via SendGameplayEvent for StateTree / external listeners
// ─────────────────────────────────────────────────────────────────────────────
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_TargetAcquired)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_TargetLost)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_LowHealth)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_TakingFire)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_ReachedPatrolPoint)
UE_DECLARE_GAMEPLAY_TAG_EXTERN(NeuralTag_Event_SquadAlert)        // Squad-wide alert broadcast
