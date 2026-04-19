// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeConfig.h
// Data-driven configuration for NeuralNative AI.
// Create a UNeuralNativeConfig asset in the editor, assign it to the
// NeuralNativeBrainComponent in your NPC Blueprint — done.
// No recompile needed to tune values.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "NeuralNativeTypes.h"
#include "NeuralNativeTargetFilter.h"
#include "NeuralNativeConfig.generated.h"

// ─────────────────────────────────────────────────────────────────────────────
//  SENSE PROFILE — Embedded in the config for each sense type
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralSightProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight", meta = (ClampMin = "0.0"))
	float SightRadius = 2000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight", meta = (ClampMin = "0.0"))
	float LoseSightRadius = 2500.f;

	/** Half-angle of vision cone in degrees. 90 = full 180° forward arc */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float PeripheralVisionHalfAngle = 70.f;

	/** How long before losing a previously-seen target (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight", meta = (ClampMin = "0.0"))
	float MaxAge = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight")
	bool bDetectEnemies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight")
	bool bDetectNeutrals = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sight")
	bool bDetectFriendlies = false;
};

USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralHearingProfile
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hearing", meta = (ClampMin = "0.0"))
	float HearingRange = 1500.f;

	/** Multiplier for sounds made by the Loud tag (gunshots, explosions) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hearing", meta = (ClampMin = "0.0"))
	float LoudSoundMultiplier = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hearing")
	bool bDetectEnemies = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hearing")
	bool bDetectNeutrals = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hearing")
	bool bDetectFriendlies = true;
};

// ─────────────────────────────────────────────────────────────────────────────
//  MOVEMENT PROFILE — Combat & patrol movement settings
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralMovementProfile
{
	GENERATED_BODY()

	/** Walk speed while patrolling or idle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float PatrolSpeed = 250.f;

	/** Run speed while engaging */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float CombatSpeed = 450.f;

	/** Sprint speed while retreating / flanking */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float SprintSpeed = 600.f;

	/** Distance at which AI tries to engage (attack range) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float PreferredEngageDistance = 600.f;

	/** Distance that triggers a retreat if enemy is closer than this */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float MinEngageDistance = 200.f;

	/** Orbit radius during strafing maneuver */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float OrbitRadius = 500.f;

	/** Chance (0-1) to strafe instead of advance when engaging */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float StrafeChance = 0.35f;

	/** Chance (0-1) to flip orbit direction randomly while strafing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OrbitDirectionFlipChance = 0.2f;

	/** Acceptance radius for MoveToLocation calls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 60.f;
};

// ─────────────────────────────────────────────────────────────────────────────
//  DECISION PROFILE — Timing and frequency of AI decisions
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralDecisionProfile
{
	GENERATED_BODY()

	/** How often high-level state decisions are evaluated (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.01"))
	float DecisionFrequency = 0.1f;

	/** How often tactical probe clusters run (seconds). Higher = cheaper */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.05"))
	float TacticalUpdateFrequency = 0.25f;

	/** How often memory records are cleaned up (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.1"))
	float MemoryCleanupFrequency = 1.0f;

	/** How many tactical probes to cast per update (8-16 recommended) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "4", ClampMax = "32"))
	int32 TacticalProbeCount = 12;

	/** Memory record expiry time (seconds). 0 = keep forever */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float MemoryDuration = 15.f;

	/** Time after losing sight before switching to Searching state */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float SightLossInvestigateDelay = 2.f;

	/** Time in Searching state before returning to Patrol/Idle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Decision", meta = (ClampMin = "0.0"))
	float SearchDuration = 10.f;
};

// ─────────────────────────────────────────────────────────────────────────────
//  HEALTH THRESHOLDS — For reactive behavior changes
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralHealthProfile
{
	GENERATED_BODY()

	/** Health % below which LowHealth tag fires and state may switch */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float LowHealthThreshold = 0.25f;

	/** Health % below which AI enters Enraged state (if Archetype supports it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EnrageThreshold = 0.15f;

	/** Should this AI retreat when low health? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bRetreatOnLowHealth = true;

	/** Should this AI enrage (speed boost, damage boost) at Enrage threshold? */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	bool bEnrageOnCritical = false;
};

// ─────────────────────────────────────────────────────────────────────────────
//  NEURALNATIVE CONFIG DATA ASSET
//  The single source of truth for an NPC archetype's entire behavior.
//  Create → Right-click → Miscellaneous → Data Asset → NeuralNativeConfig
// ─────────────────────────────────────────────────────────────────────────────
UCLASS(BlueprintType, Blueprintable, meta = (DisplayName = "NeuralNative Config"))
class NEURALNATIVE_API UNeuralNativeConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UNeuralNativeConfig();

	// ── Archetype Tags ───────────────────────────────────────────────────────
	/** Define this NPC's role. These tags drive all branch decisions. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Identity")
	FGameplayTagContainer ArchetypeTags;

	/** Team affiliation tag. Used for friendly-fire / perception filters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Identity")
	FGameplayTag TeamTag;

	/** Unique name / designation for debug output */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Identity")
	FName DesignatorName = "NPC_Generic";

	// ── Profiles ─────────────────────────────────────────────────────────────
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Senses")
	FNeuralSightProfile SightProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Senses")
	FNeuralHearingProfile HearingProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Movement")
	FNeuralMovementProfile MovementProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Decision")
	FNeuralDecisionProfile DecisionProfile;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Health")
	FNeuralHealthProfile HealthProfile;


	// ── Target Detection ─────────────────────────────────────────────────────
	/**
	 * Defines WHO this AI will hunt and attack.
	 * By default searches for actors tagged "PlayerCharacter".
	 * Change ActorTagFilters to match your project's player tag.
	 * You can also override this per-instance on the BrainComponent.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Detection",
		meta = (DisplayPriority = 1))
	FNeuralTargetFilter TargetFilter;

	// ── Patrol ───────────────────────────────────────────────────────────────
	/** Set patrol points inline or leave empty for random wandering */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol")
	TArray<FNeuralPatrolPoint> PatrolPoints;

	/** If true, AI randomly wanders near its spawn when no patrol points set */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol")
	bool bRandomWanderIfNoPatrol = true;

	/** Wander radius from spawn point */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol",
		meta = (EditCondition = "bRandomWanderIfNoPatrol", ClampMin = "100.0"))
	float WanderRadius = 800.f;

	// ── Debug ────────────────────────────────────────────────────────────────
	/** Draw debug spheres / lines in editor & PIE for this archetype */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Debug")
	bool bDrawDebugSenses = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Debug")
	bool bDrawDebugTacticalProbes = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Debug")
	bool bDrawDebugState = false;
};
