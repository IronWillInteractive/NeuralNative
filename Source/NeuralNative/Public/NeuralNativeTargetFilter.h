// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeTargetFilter.h
//
// Defines WHO the AI will hunt.
// The AI scans any actor that matches ONE OR MORE of:
//   - Actor Tags   (e.g. "PlayerCharacter", "Boss", "Vehicle")
//   - Class names  (e.g. "BP_ThirdPersonCharacter")
//   - A base C++ class filter (e.g. ACharacter)
//   - Gameplay Tags on the target's NeuralNative Brain (e.g. AI.Team.Hostile)
//
// Everything is instance-editable and fully Blueprint-exposed.
// No hardcoded strings. Set it per-config asset, per-instance, or override at runtime.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeuralNativeTargetFilter.generated.h"

// ─────────────────────────────────────────────────────────────────────────────
//  HOW THE AI IDENTIFIES A VALID TARGET
// ─────────────────────────────────────────────────────────────────────────────
UENUM(BlueprintType)
enum class ENeuralTargetMatchMode : uint8
{
	/**
	 * ANY match wins — target is valid if it matches at least one filter.
	 * Best for broad "attack everything that is a player or enemy" setups.
	 */
	MatchAny  UMETA(DisplayName = "Match Any (OR)"),

	/**
	 * ALL filters must match — target is valid only if every enabled filter passes.
	 * Best for very specific targeting like "only armed player characters".
	 */
	MatchAll  UMETA(DisplayName = "Match All (AND)"),
};

// ─────────────────────────────────────────────────────────────────────────────
//  FILTER: ACTOR TAG ENTRY
//  One entry in the "search by actor tag" list.
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralActorTagFilter
{
	GENERATED_BODY()

	/**
	 * The Actor Tag to search for (set on the target actor in its Details panel
	 * under Actor → Tags). Default is "PlayerCharacter" — change per project.
	 * Example values: "PlayerCharacter", "Enemy", "Boss", "Vehicle", "Civilian"
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (DisplayName = "Actor Tag"))
	FName TagName = FName("PlayerCharacter");

	/** If false, this entry is skipped entirely */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter")
	bool bEnabled = true;

	/** Threat weight multiplier when this tag matches (higher = higher priority) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float ThreatWeightMultiplier = 1.0f;
};

// ─────────────────────────────────────────────────────────────────────────────
//  FILTER: CLASS NAME ENTRY
//  Match by Blueprint or C++ class name.
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralClassFilter
{
	GENERATED_BODY()

	/**
	 * Name of the class to match (Blueprint name or C++ class name).
	 * Example: "BP_PlayerCharacter", "AThirdPersonCharacter"
	 * Partial matching supported (contains check).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (DisplayName = "Class Name (Partial OK)"))
	FString ClassName = TEXT("PlayerCharacter");

	/** If false, this entry is skipped entirely */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float ThreatWeightMultiplier = 1.0f;
};

// ─────────────────────────────────────────────────────────────────────────────
//  FILTER: GAMEPLAY TAG ENTRY
//  Match targets that have a specific Gameplay Tag on their own Tag container
//  OR on their NeuralNativeBrainComponent.
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralGameplayTagFilter
{
	GENERATED_BODY()

	/**
	 * The Gameplay Tag the target must have.
	 * The AI checks both the target's IGameplayTagAssetInterface
	 * and any NeuralNativeBrainComponent on the target.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (DisplayName = "Required Gameplay Tag"))
	FGameplayTag RequiredTag;

	/** If false, this entry is skipped entirely */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Target Filter",
		meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float ThreatWeightMultiplier = 1.0f;
};

// ─────────────────────────────────────────────────────────────────────────────
//  MASTER TARGET FILTER STRUCT
//  Embedded in UNeuralNativeConfig and UNeuralNativeBrainComponent.
//  Everything here is instance-editable from the Details panel.
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralTargetFilter
{
	GENERATED_BODY()

	// ── Match Logic ───────────────────────────────────────────────────────────
	/**
	 * How filters combine. MatchAny = hit any one filter = valid target.
	 * MatchAll = must pass every enabled filter.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayPriority = 0))
	ENeuralTargetMatchMode MatchMode = ENeuralTargetMatchMode::MatchAny;

	// ── Actor Tag Filters (Most common, easiest to use) ───────────────────────
	/**
	 * List of Actor Tags to search for on potential targets.
	 * Set these tags on your Player Character (or any actor) in the Details panel
	 * under Actor → Tags.
	 *
	 * DEFAULT: Searches for "PlayerCharacter" — change to match YOUR project.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Actor Tags To Target", TitleProperty = "TagName"))
	TArray<FNeuralActorTagFilter> ActorTagFilters =
	{
		FNeuralActorTagFilter{ FName("PlayerCharacter"), true, 1.0f }
	};

	// ── Class Name Filters ────────────────────────────────────────────────────
	/**
	 * Match by class name. Useful when you can't add actor tags.
	 * Partial match: "PlayerChar" matches "BP_PlayerCharacter".
	 * Leave empty to skip class-name filtering.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Class Names To Target", TitleProperty = "ClassName"))
	TArray<FNeuralClassFilter> ClassNameFilters;

	// ── Gameplay Tag Filters ──────────────────────────────────────────────────
	/**
	 * Match targets by Gameplay Tag (on their tag interface or BrainComponent).
	 * Leave empty to skip gameplay tag filtering.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Gameplay Tags To Target", TitleProperty = "RequiredTag"))
	TArray<FNeuralGameplayTagFilter> GameplayTagFilters;

	// ── Must-Be-Alive Filter ──────────────────────────────────────────────────
	/**
	 * If true, only target actors that implement INeuralNativeInterface
	 * and have HP > 0. Prevents targeting corpses.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Only Target Living (Interface HP Check)"))
	bool bRequireLiving = false;

	// ── Team Filter ───────────────────────────────────────────────────────────
	/**
	 * If set, only target actors on opposing teams.
	 * Requires target to implement IGenericTeamAgentInterface
	 * OR have a NeuralNativeBrainComponent with a team tag.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Only Target Hostile Teams"))
	bool bOnlyTargetHostileTeams = true;

	// ── Distance Pre-filter ───────────────────────────────────────────────────
	/**
	 * Hard cap on target search distance (world units).
	 * 0 = no limit (rely on perception range).
	 * Set this to limit target acquisition before perception checks.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (ClampMin = "0.0", DisplayName = "Max Target Acquisition Distance (0=Unlimited)"))
	float MaxAcquisitionDistance = 0.f;

	// ── Periodic Scan ─────────────────────────────────────────────────────────
	/**
	 * If true, the AI periodically scans for targets by overlap sphere
	 * in ADDITION to perception events. Useful for finding targets
	 * that don't have a UAIPerceptionStimuliSource component.
	 * Slightly more CPU cost. Recommended for player characters.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Enable Active Sphere Scan"))
	bool bEnableActiveScan = true;

	/**
	 * How often the active sphere scan runs (seconds).
	 * 0.5 is a good default (twice per second).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (EditCondition = "bEnableActiveScan", ClampMin = "0.1",
			DisplayName = "Active Scan Interval (seconds)"))
	float ActiveScanInterval = 0.5f;

	/**
	 * Radius of the active sphere scan (world units).
	 * Should match or be slightly larger than SightRadius.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (EditCondition = "bEnableActiveScan", ClampMin = "100.0",
			DisplayName = "Active Scan Radius"))
	float ActiveScanRadius = 2500.f;

	/**
	 * Channel to trace against for line-of-sight confirmation during scan.
	 * Default: Visibility
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (EditCondition = "bEnableActiveScan",
			DisplayName = "LoS Trace Channel"))
	TEnumAsByte<ETraceTypeQuery> LoSTraceChannel = TraceTypeQuery1; // Visibility

	// ── Ignore List ───────────────────────────────────────────────────────────
	/**
	 * Actors to never target, regardless of tags or class.
	 * Useful to exclude specific actors like turrets, doors, etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Ignored Actors"))
	TArray<TSoftObjectPtr<AActor>> IgnoredActors;

	/**
	 * Actor tags that disqualify a target regardless of matching filters above.
	 * Example: Add "Friendly" or "Untargetable" here.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Filter",
		meta = (DisplayName = "Excluded Actor Tags"))
	TArray<FName> ExcludedActorTags;
};

// ─────────────────────────────────────────────────────────────────────────────
//  FREE FUNCTIONS (used by BrainComponent)
// ─────────────────────────────────────────────────────────────────────────────

/**
 * Test whether a given actor passes the filter.
 * @param Candidate    The actor to evaluate
 * @param Filter       The filter to check against
 * @param SelfActor    The AI itself (excluded from results)
 * @param OutWeight    Accumulated threat weight multiplier from matching filters
 * @return true if the actor is a valid target
 */
bool NEURALNATIVE_API NeuralTargetPassesFilter(
	const AActor* Candidate,
	const FNeuralTargetFilter& Filter,
	const AActor* SelfActor,
	float& OutWeight);
