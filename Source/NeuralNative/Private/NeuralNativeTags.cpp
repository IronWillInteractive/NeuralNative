// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk

#include "NeuralNativeTags.h"

// ─────────────────────────────────────────────────────────────────────────────
//  All NeuralNative native Gameplay Tags defined here.
//  UE_DEFINE_GAMEPLAY_TAG registers them into the global tag table at module
//  startup — no DefaultGameplayTags.ini edit required.
// ─────────────────────────────────────────────────────────────────────────────

// Archetypes
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Skirmisher,  "AI.Archetype.Skirmisher")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Bulwark,     "AI.Archetype.Bulwark")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Sniper,      "AI.Archetype.Sniper")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Brawler,     "AI.Archetype.Brawler")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Support,     "AI.Archetype.Support")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Stealth,     "AI.Archetype.Stealth")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Drone,       "AI.Archetype.Drone")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Archetype_Boss,        "AI.Archetype.Boss")

// Status
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Alert,          "AI.Status.Alert")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Suppressed,     "AI.Status.Suppressed")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Enraged,        "AI.Status.Enraged")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Staggered,      "AI.Status.Staggered")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Blinded,        "AI.Status.Blinded")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Status_Dead,           "AI.Status.Dead")

// Combat Maneuvers
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Combat_Strafing,       "AI.Combat.Strafing")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Combat_Advancing,      "AI.Combat.Advancing")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Combat_Retreating,     "AI.Combat.Retreating")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Combat_TakingCover,    "AI.Combat.TakingCover")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Combat_Flanking,       "AI.Combat.Flanking")

// Senses
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Sense_Sight,           "AI.Sense.Sight")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Sense_Hearing,         "AI.Sense.Hearing")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Sense_Damage,          "AI.Sense.Damage")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Sense_Touch,           "AI.Sense.Touch")

// Teams
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Team_Friendly,         "AI.Team.Friendly")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Team_Hostile,          "AI.Team.Hostile")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Team_Neutral,          "AI.Team.Neutral")

// Events
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_TargetAcquired,  "AI.Event.TargetAcquired")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_TargetLost,      "AI.Event.TargetLost")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_LowHealth,       "AI.Event.LowHealth")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_TakingFire,      "AI.Event.TakingFire")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_ReachedPatrolPoint, "AI.Event.ReachedPatrolPoint")
UE_DEFINE_GAMEPLAY_TAG(NeuralTag_Event_SquadAlert,      "AI.Event.SquadAlert")
