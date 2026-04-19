// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeBrainComponent.h
// The single component you add to any Character or Pawn to make it a NeuralNative AI.
// ZERO other setup required. Drop it on. The rest is automatic.
//
// SETUP:
//   1. Add UNeuralNativeBrainComponent to your Character Blueprint.
//   2. Optionally assign a UNeuralNativeConfig Data Asset in Details.
//   3. Done.
//
// EXTENDING (C++):
//   Subclass UNeuralNativeBrainComponent and override:
//     - OnStateEntered(ENeuralState)
//     - OnStateExited(ENeuralState)
//     - OnDecisionTick(float DeltaTime)
//     - ScoreTacticalProbe(FNeuralTacticalProbe&, AActor* Threat)

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "NeuralNativeTypes.h"
#include "NeuralNativeConfig.h"
#include "NeuralNativeTargetFilter.h"
#include "NeuralNativeBrainComponent.generated.h"

class ANeuralNativeAIController;
class UNavigationSystemV1;
class UNeuralNativeConfig;

// ─────────────────────────────────────────────────────────────────────────────
//  DELEGATES — Blueprint-assignable events for every major AI transition
// ─────────────────────────────────────────────────────────────────────────────

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnNeuralStateChanged, ENeuralState, OldState, ENeuralState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNeuralTargetAcquired, AActor*, Target);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNeuralTargetLost, AActor*, LastTarget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNeuralLowHealth, float, HealthPercent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNeuralSenseEvent, ENeuralSenseResult, SenseResult);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNeuralPatrolPointReached, int32, PatrolIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNeuralEnraged);

// ─────────────────────────────────────────────────────────────────────────────
//  UNeuralNativeBrainComponent
// ─────────────────────────────────────────────────────────────────────────────
UCLASS(ClassGroup = "NeuralNative", Blueprintable, BlueprintType,
	meta = (BlueprintSpawnableComponent, DisplayName = "NeuralNative Brain"))
class NEURALNATIVE_API UNeuralNativeBrainComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UNeuralNativeBrainComponent();

	// ═══════════════════════════════════════════════════════════════════════
	//  CONFIGURATION — Set in Blueprint Details panel
	// ═══════════════════════════════════════════════════════════════════════

	/**
	 * Assign a NeuralNativeConfig Data Asset to configure this NPC.
	 * If null, sensible defaults are used for a generic melee fighter.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Config",
		meta = (DisplayPriority = 0))
	TObjectPtr<UNeuralNativeConfig> Config;

	/**
	 * Override the starting state. Defaults to Patrolling if patrol points set,
	 * or Idle if no config / wander disabled.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Config")
	ENeuralState InitialState = ENeuralState::Patrolling;

	/** Tags added to this NPC at spawn (merged with Config->ArchetypeTags). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Config")
	FGameplayTagContainer InstanceTags;

	// ═══════════════════════════════════════════════════════════════════════
	//  TARGET DETECTION — Per-instance override of config targeting rules
	//  These settings take precedence over Config->TargetFilter when
	//  bOverrideTargetFilter = true, allowing per-NPC targeting behavior
	//  without creating a separate Config Data Asset.
	// ═══════════════════════════════════════════════════════════════════════

	/**
	 * If true, the InstanceTargetFilter below overrides Config->TargetFilter.
	 * Useful for one-off NPCs that target different things than their archetype.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Detection",
		meta = (DisplayPriority = 0))
	bool bOverrideTargetFilter = false;

	/**
	 * Per-instance target filter. Only used when bOverrideTargetFilter = true.
	 *
	 * QUICK SETUP: Set ActorTagFilters[0].TagName to the tag on your player.
	 * Default tag is "PlayerCharacter" — set it on your player in Details > Tags.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Target Detection",
		meta = (EditCondition = "bOverrideTargetFilter", DisplayPriority = 1))
	FNeuralTargetFilter InstanceTargetFilter;


	// ═══════════════════════════════════════════════════════════════════════
	//  BLUEPRINT DELEGATES — Wire these in your NPC Blueprint
	// ═══════════════════════════════════════════════════════════════════════

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralTargetAcquired OnTargetAcquired;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralTargetLost OnTargetLost;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralLowHealth OnLowHealth;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralSenseEvent OnSenseEvent;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralPatrolPointReached OnPatrolPointReached;

	UPROPERTY(BlueprintAssignable, Category = "NeuralNative|Events")
	FOnNeuralEnraged OnEnraged;

	// ═══════════════════════════════════════════════════════════════════════
	//  PUBLIC API — Callable from Blueprint or C++
	// ═══════════════════════════════════════════════════════════════════════

	/** Force an immediate state transition */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Control",
		meta = (DefaultToSelf = "Target"))
	void SetNeuralState(ENeuralState NewState);

	/** Get the current AI state */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Control")
	ENeuralState GetNeuralState() const { return CurrentState; }

	/** Force the AI to target a specific actor immediately */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Control",
		meta = (DefaultToSelf = "Target"))
	void ForceSetTarget(AActor* NewTarget);

	/** Force the AI into full retreat toward a location */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Control")
	void ForceRetreat(FVector RetreatDestination = FVector::ZeroVector);

	/** Force AI to investigate a location (plays Searching state at that point) */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Control")
	void ForceInvestigate(FVector Location);

	/** Immediately send a squad-wide alert through the perception system */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Control")
	void BroadcastSquadAlert(AActor* ThreatActor);

	/** Add a runtime gameplay tag (e.g. Status.Suppressed) */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Tags")
	void AddNeuralTag(FGameplayTag Tag);

	/** Remove a runtime gameplay tag */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Tags")
	void RemoveNeuralTag(FGameplayTag Tag);

	/** Query the runtime tag container */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tags")
	bool HasTag(FGameplayTag Tag) const;

	/** Get all active tags */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tags")
	FGameplayTagContainer GetAllTags() const { return RuntimeTags; }

	/** Returns the current primary threat target (nullptr if none) */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Memory")
	AActor* GetCurrentTarget() const;

	/** Returns the last known location of the primary target */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Memory")
	FVector GetLastKnownTargetLocation() const;

	/** Returns true if AI currently has confirmed line-of-sight to target */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Memory")
	bool HasLineOfSightToTarget() const;

	/** Returns health percentage [0-1] of the owning pawn via INeuralNativeInterface */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Health")
	float GetOwnerHealthPercent() const;

	/** Manually notify a damage event to trigger reactive logic */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Health")
	void NotifyTookDamage(float DamageAmount, AActor* DamageInstigator);

	/** Returns the best scoring tactical probe from the last update */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tactical")
	FNeuralTacticalProbe GetBestTacticalProbe() const { return BestProbe; }

	/** Returns the cached controller reference */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Refs")
	ANeuralNativeAIController* GetNeuralController() const { return NeuralController.Get(); }


	// ─────────────────────────────────────────────────────────────────────────
	//  TARGET FILTER RUNTIME API
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Adds an actor tag to the AI's target filter at runtime.
	 * The AI will start treating actors with this tag as valid targets immediately.
	 * @param TagName  e.g. "PlayerCharacter", "Enemy", "Boss"
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Add Target Actor Tag"))
	void AddTargetActorTag(FName TagName, float ThreatWeight = 1.0f);

	/**
	 * Removes an actor tag from the AI's runtime target filter.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Remove Target Actor Tag"))
	void RemoveTargetActorTag(FName TagName);

	/**
	 * Clears ALL actor tag filters, then sets a single new one.
	 * Use this when switching an NPC's target type mid-game.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Set Target Actor Tag (Replace All)"))
	void SetTargetActorTag(FName TagName, float ThreatWeight = 1.0f);

	/**
	 * Adds a class name to the AI's target class filter at runtime.
	 * Partial name matching is supported.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Add Target Class Name"))
	void AddTargetClassName(const FString& ClassName, float ThreatWeight = 1.0f);

	/**
	 * Adds a Gameplay Tag to the filter — the AI will target actors that have this tag.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Add Target Gameplay Tag"))
	void AddTargetGameplayTag(FGameplayTag Tag, float ThreatWeight = 1.0f);

	/**
	 * Adds an actor to the permanent ignore list — this actor will never be targeted.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Add Ignored Actor"))
	void AddIgnoredActor(AActor* IgnoredActor);

	/**
	 * Returns the active filter being used (instance override or config).
	 * Use this to inspect current targeting rules at runtime.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Get Active Target Filter"))
	FNeuralTargetFilter GetActiveTargetFilter() const;

	/**
	 * Tests whether a given actor would pass the current target filter.
	 * Great for Blueprint logic that needs to know "can I shoot this actor?".
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Would Target Actor"))
	bool WouldTargetActor(AActor* Candidate) const;

	/**
	 * Forces a manual target scan right now (ignores scan interval timer).
	 * Useful after spawning or teleporting to immediately acquire targets.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Target Detection",
		meta = (DisplayName = "Force Target Scan Now"))
	void ForceScanForTargets();

	/**
	 * Returns all actors currently in the AI's memory (all sensed actors,
	 * not just the primary target).
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Memory",
		meta = (DisplayName = "Get All Memory Records"))
	TArray<AActor*> GetAllMemoryActors() const;

	/**
	 * Returns all actors in memory that currently pass the target filter.
	 * Useful for multi-target logic (grenade targeting, area-of-effect).
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Memory",
		meta = (DisplayName = "Get All Valid Targets"))
	TArray<AActor*> GetAllValidTargets() const;

	// ═══════════════════════════════════════════════════════════════════════
	//  COMPONENT OVERRIDES
	// ═══════════════════════════════════════════════════════════════════════
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ═══════════════════════════════════════════════════════════════════════
	//  VIRTUAL EXTENSION POINTS — Override these in subclasses
	// ═══════════════════════════════════════════════════════════════════════

	/** Called when entering a new state. Override to add custom entry logic. */
	UFUNCTION(BlueprintNativeEvent, Category = "NeuralNative|Extension")
	void OnStateEntered(ENeuralState NewState);
	virtual void OnStateEntered_Implementation(ENeuralState NewState) {}

	/** Called when exiting a state. Override to add custom exit logic. */
	UFUNCTION(BlueprintNativeEvent, Category = "NeuralNative|Extension")
	void OnStateExited(ENeuralState OldState);
	virtual void OnStateExited_Implementation(ENeuralState OldState) {}

	/**
	 * Called every DecisionFrequency seconds. Override to inject custom decision logic.
	 * Call Super::OnDecisionTick(DeltaTime) to retain default behavior.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NeuralNative|Extension")
	void OnDecisionTick(float DeltaTime);
	virtual void OnDecisionTick_Implementation(float DeltaTime);

	/**
	 * Override to customize tactical probe scoring.
	 * @param Probe  The probe to score (modify Probe.Score)
	 * @param Threat The primary threat actor
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NeuralNative|Extension")
	void ScoreTacticalProbe(UPARAM(ref) FNeuralTacticalProbe& Probe, AActor* Threat);
	virtual void ScoreTacticalProbe_Implementation(FNeuralTacticalProbe& Probe, AActor* Threat);

	// ═══════════════════════════════════════════════════════════════════════
	//  PERCEPTION CALLBACK (called by ANeuralNativeAIController)
	// ═══════════════════════════════════════════════════════════════════════
	void HandleSenseUpdate(AActor* SensedActor, FAIStimulus Stimulus);

protected:
	// ── Internal: State Machine ───────────────────────────────────────────────
	void ExecuteStateIdle(float DeltaTime);
	void ExecuteStatePatrolling(float DeltaTime);
	void ExecuteStateInvestigating(float DeltaTime);
	void ExecuteStateAlerted(float DeltaTime);
	void ExecuteStateEngaging(float DeltaTime);
	void ExecuteStateStrafing(float DeltaTime);
	void ExecuteStateSuppressed(float DeltaTime);
	void ExecuteStateRetreating(float DeltaTime);
	void ExecuteStateSearching(float DeltaTime);

	// ── Internal: Initialization ──────────────────────────────────────────────
	void InitializeBrain();
	void EnsureAIController();
	void BuildDefaultConfig();

	// ── Internal: Patrol ─────────────────────────────────────────────────────
	void AdvancePatrolPoint();
	void RequestWander();
	bool IsAtPatrolPoint() const;

	// ── Internal: Tactical ────────────────────────────────────────────────────
	void RunTacticalProbes(AActor* Threat);
	void RunOrbitStrafe(AActor* Threat, float DeltaTime);
	bool TryLineOfSightCheck(const FVector& From, const FVector& To) const;

	// ── Internal: Memory ─────────────────────────────────────────────────────
	void UpdateMemoryRecord(AActor* Actor, bool bVisible, const FVector& Location, float ThreatScore = 1.f);
	FNeuralMemoryRecord* FindOrCreateMemoryRecord(AActor* Actor);
	void PurgeExpiredMemory();
	AActor* SelectBestTarget() const;

	// ── Internal: Health Monitoring ───────────────────────────────────────────
	void CheckHealthThresholds();

	// ── Internal: Debug ───────────────────────────────────────────────────────
	void DrawDebugSenses() const;
	void DrawDebugProbes() const;
	void DrawDebugStateLabel() const;

private:
	// ── Controller & Owner Cache ──────────────────────────────────────────────
	TWeakObjectPtr<ANeuralNativeAIController> NeuralController;
	TWeakObjectPtr<APawn>                     OwnerPawn;
	FVector                                   SpawnLocation;

	// ── State ─────────────────────────────────────────────────────────────────
	ENeuralState CurrentState  = ENeuralState::Idle;
	ENeuralState PreviousState = ENeuralState::Idle;

	// ── Tags (runtime) ───────────────────────────────────────────────────────
	FGameplayTagContainer RuntimeTags;

	// ── Memory ────────────────────────────────────────────────────────────────
	TArray<FNeuralMemoryRecord> MemoryRecords;

	// Primary target (highest threat score)
	TWeakObjectPtr<AActor> PrimaryTarget;

	// ── Patrol ────────────────────────────────────────────────────────────────
	int32 CurrentPatrolIndex = 0;
	bool  bWaitingAtPatrol   = false;
	float PatrolWaitTimer    = 0.f;

	// ── Searching ─────────────────────────────────────────────────────────────
	FVector InvestigateLocation  = FVector::ZeroVector;
	float   SearchTimer          = 0.f;
	float   SightLossTimer       = -1.f;

	// ── Orbit Strafe ─────────────────────────────────────────────────────────
	float OrbitDirection     =  1.f;   // +1 = clockwise, -1 = counter
	float OrbitAngleAccum    =  0.f;
	float OrbitFlipTimer     =  0.f;

	// ── Decision Timers ───────────────────────────────────────────────────────
	float DecisionTimer       = 0.f;
	float TacticalTimer       = 0.f;
	float MemoryCleanupTimer  = 0.f;

	// ── Tactical Result ───────────────────────────────────────────────────────
	FNeuralTacticalProbe BestProbe;

	// ── Health Tracking ───────────────────────────────────────────────────────
	bool bLowHealthFired   = false;
	bool bEnrageFired      = false;


	// ── Target Detection ──────────────────────────────────────────────────────
	// Runtime-mutable filter (merged from config + instance overrides + API calls)
	FNeuralTargetFilter ActiveFilter;
	float ActiveScanTimer = 0.f;

	// Internal scan implementation
	void RunActiveScan();
	const FNeuralTargetFilter& GetFilterRef() const;
	void RebuildActiveFilter();

	// ── Fallback config (used when no Config asset assigned) ──────────────────
	UPROPERTY()
	TObjectPtr<UNeuralNativeConfig> FallbackConfig;
};
