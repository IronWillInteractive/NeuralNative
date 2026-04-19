// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeBrainComponent.cpp
// Core state machine, perception routing, active scan, memory system,
// tactical probes, orbit-strafe, patrol, and health monitoring.

#include "NeuralNativeBrainComponent.h"
#include "NeuralNativeAIController.h"
#include "NeuralNativeConfig.h"
#include "NeuralNativeInterface.h"
#include "NeuralNativeTargetFilter.h"
#include "NeuralNativeTags.h"
#include "NeuralNativeTacticalLib.h"

#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshPath.h"

#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISense_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Damage.h"
#include "Perception/AIPerceptionStimuliSourceComponent.h"

#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "DrawDebugHelpers.h"
#include "Math/UnrealMathUtility.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogNeuralNative, Log, All);

// ─────────────────────────────────────────────────────────────────────────────
//  CONSTRUCTOR
// ─────────────────────────────────────────────────────────────────────────────
UNeuralNativeBrainComponent::UNeuralNativeBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.f; // Full framerate for movement smoothness
}

// ─────────────────────────────────────────────────────────────────────────────
//  BEGIN PLAY
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeBrain();
}

void UNeuralNativeBrainComponent::InitializeBrain()
{
	OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn.IsValid())
	{
		UE_LOG(LogNeuralNative, Warning,
			TEXT("[NeuralNative] %s — BrainComponent must be on a Pawn or Character. Disabling."),
			*GetNameSafe(GetOwner()));
		SetComponentTickEnabled(false);
		return;
	}

	SpawnLocation = OwnerPawn->GetActorLocation();

	// ── Build fallback config if none assigned ─────────────────────────────
	if (!Config)
	{
		FallbackConfig = NewObject<UNeuralNativeConfig>(this, TEXT("FallbackConfig"));
		UE_LOG(LogNeuralNative, Log,
			TEXT("[NeuralNative] %s — No Config assigned. Using built-in defaults. "
			     "Target tag: 'PlayerCharacter'."), *GetNameSafe(GetOwner()));
	}

	// ── Merge instance tags with config tags ──────────────────────────────
	RuntimeTags = InstanceTags;
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	RuntimeTags.AppendTags(ActiveConfig->ArchetypeTags);

	// ── Build active filter ───────────────────────────────────────────────
	RebuildActiveFilter();

	// ── Ensure AI Controller ──────────────────────────────────────────────
	EnsureAIController();

	// ── Start state machine ───────────────────────────────────────────────
	// Choose initial state based on patrol config
	if (InitialState == ENeuralState::Patrolling)
	{
		const bool bHasPatrol = ActiveConfig->PatrolPoints.Num() > 0
			|| ActiveConfig->bRandomWanderIfNoPatrol;
		CurrentState = bHasPatrol ? ENeuralState::Patrolling : ENeuralState::Idle;
	}
	else
	{
		CurrentState = InitialState;
	}

	OnStateEntered(CurrentState);

	UE_LOG(LogNeuralNative, Log, TEXT("[NeuralNative] %s — Brain online. State: %s"),
		*GetNameSafe(GetOwner()),
		*UEnum::GetValueAsString(CurrentState));
}

void UNeuralNativeBrainComponent::EnsureAIController()
{
	if (!OwnerPawn.IsValid()) return;

	AAIController* ExistingCtrl = Cast<AAIController>(OwnerPawn->GetController());

	if (!ExistingCtrl)
	{
		// Auto-spawn our controller
		UWorld* World = GetWorld();
		if (!World) return;

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ANeuralNativeAIController* NewCtrl = World->SpawnActor<ANeuralNativeAIController>(
			ANeuralNativeAIController::StaticClass(),
			OwnerPawn->GetActorLocation(),
			OwnerPawn->GetActorRotation(),
			Params);

		if (NewCtrl)
		{
			NewCtrl->Possess(OwnerPawn.Get());
			NeuralController = NewCtrl;
			UE_LOG(LogNeuralNative, Log, TEXT("[NeuralNative] %s — Auto-spawned NeuralNativeAIController."),
				*GetNameSafe(GetOwner()));
		}
	}
	else
	{
		// Try to use existing NeuralNative controller, or wrap existing controller
		NeuralController = Cast<ANeuralNativeAIController>(ExistingCtrl);
		if (!NeuralController.IsValid())
		{
			UE_LOG(LogNeuralNative, Warning,
				TEXT("[NeuralNative] %s — Existing controller is not ANeuralNativeAIController. "
				     "Perception will work through AI Perception if configured on the existing controller."),
				*GetNameSafe(GetOwner()));
		}
	}

	// Configure perception on our controller
	if (NeuralController.IsValid())
	{
		const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
		NeuralController->ConfigurePerception(ActiveConfig);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  END PLAY
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

// ─────────────────────────────────────────────────────────────────────────────
//  TICK — Main brain loop
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerPawn.IsValid() || CurrentState == ENeuralState::Dead) return;

	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();

	// ── High-level decision timer ─────────────────────────────────────────
	DecisionTimer += DeltaTime;
	if (DecisionTimer >= ActiveConfig->DecisionProfile.DecisionFrequency)
	{
		DecisionTimer = 0.f;
		OnDecisionTick(DeltaTime);
	}

	// ── Tactical probe timer ──────────────────────────────────────────────
	TacticalTimer += DeltaTime;
	if (TacticalTimer >= ActiveConfig->DecisionProfile.TacticalUpdateFrequency)
	{
		TacticalTimer = 0.f;
		if (AActor* Target = GetCurrentTarget())
		{
			RunTacticalProbes(Target);
		}
	}

	// ── Memory cleanup timer ──────────────────────────────────────────────
	MemoryCleanupTimer += DeltaTime;
	if (MemoryCleanupTimer >= ActiveConfig->DecisionProfile.MemoryCleanupFrequency)
	{
		MemoryCleanupTimer = 0.f;
		PurgeExpiredMemory();
	}

	// ── Active scan timer ─────────────────────────────────────────────────
	if (ActiveFilter.bEnableActiveScan)
	{
		ActiveScanTimer += DeltaTime;
		if (ActiveScanTimer >= ActiveFilter.ActiveScanInterval)
		{
			ActiveScanTimer = 0.f;
			RunActiveScan();
		}
	}

	// ── Health thresholds ─────────────────────────────────────────────────
	CheckHealthThresholds();

	// ── Per-state movement logic (runs every frame for smooth movement) ───
	switch (CurrentState)
	{
	case ENeuralState::Idle:          ExecuteStateIdle(DeltaTime);          break;
	case ENeuralState::Patrolling:    ExecuteStatePatrolling(DeltaTime);    break;
	case ENeuralState::Investigating: ExecuteStateInvestigating(DeltaTime); break;
	case ENeuralState::Alerted:       ExecuteStateAlerted(DeltaTime);       break;
	case ENeuralState::Engaging:      ExecuteStateEngaging(DeltaTime);      break;
	case ENeuralState::Strafing:      ExecuteStateStrafing(DeltaTime);      break;
	case ENeuralState::Suppressed:    ExecuteStateSuppressed(DeltaTime);    break;
	case ENeuralState::Retreating:    ExecuteStateRetreating(DeltaTime);    break;
	case ENeuralState::Searching:     ExecuteStateSearching(DeltaTime);     break;
	default: break;
	}

	// ── Debug drawing ─────────────────────────────────────────────────────
	if (ActiveConfig->bDrawDebugSenses)        DrawDebugSenses();
	if (ActiveConfig->bDrawDebugTacticalProbes) DrawDebugProbes();
	if (ActiveConfig->bDrawDebugState)         DrawDebugStateLabel();
}

// ─────────────────────────────────────────────────────────────────────────────
//  DECISION TICK (virtual — override to inject custom logic)
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::OnDecisionTick_Implementation(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();

	// Update primary target selection from memory
	AActor* BestTarget = SelectBestTarget();

	if (BestTarget != GetCurrentTarget())
	{
		AActor* OldTarget = GetCurrentTarget();

		if (BestTarget)
		{
			// New target acquired
			UpdateMemoryRecord(BestTarget, true, BestTarget->GetActorLocation(), 1.f);
			PrimaryTarget = BestTarget;

			OnTargetAcquired.Broadcast(BestTarget);
			OnNeuralTargetAcquired_Implementation(BestTarget);
			AddNeuralTag(NeuralTag_Status_Alert);

			UE_LOG(LogNeuralNative, Verbose, TEXT("[NeuralNative] %s — Target acquired: %s"),
				*GetNameSafe(GetOwner()), *GetNameSafe(BestTarget));

			// Route into appropriate engage state
			const bool bWantStrafe = RuntimeTags.HasTag(NeuralTag_Archetype_Skirmisher)
				|| FMath::FRand() < ActiveConfig->MovementProfile.StrafeChance;
			SetNeuralState(bWantStrafe ? ENeuralState::Strafing : ENeuralState::Engaging);
		}
		else if (OldTarget && !BestTarget)
		{
			// Target lost
			OnTargetLost.Broadcast(OldTarget);
			OnNeuralTargetLost_Implementation(OldTarget);
			PrimaryTarget.Reset();

			SightLossTimer = GetWorld()->GetTimeSeconds();
			SetNeuralState(ENeuralState::Searching);
		}
	}

	// ── Sight loss → investigate delay ───────────────────────────────────
	if (CurrentState == ENeuralState::Searching && SightLossTimer > 0.f)
	{
		// Handled in ExecuteStateSearching
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: IDLE
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateIdle(float DeltaTime)
{
	// Do nothing — waiting for perception to trigger
	if (NeuralController.IsValid())
	{
		NeuralController->NeuralStopMovement();
		NeuralController->NeuralClearFocus();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: PATROLLING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStatePatrolling(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	NeuralController->NeuralClearFocus();

	// Set walk speed
	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.PatrolSpeed;
	}

	if (bWaitingAtPatrol)
	{
		PatrolWaitTimer -= DeltaTime;
		if (PatrolWaitTimer <= 0.f)
		{
			bWaitingAtPatrol = false;
			AdvancePatrolPoint();
		}
		return;
	}

	// Move to patrol point or wander
	if (ActiveConfig->PatrolPoints.Num() > 0)
	{
		const FNeuralPatrolPoint& PP = ActiveConfig->PatrolPoints[CurrentPatrolIndex];

		// Skip tag-gated points
		if (PP.RequiredTag.IsValid() && !RuntimeTags.HasTag(PP.RequiredTag))
		{
			AdvancePatrolPoint();
			return;
		}

		if (IsAtPatrolPoint())
		{
			OnPatrolPointReached.Broadcast(CurrentPatrolIndex);
			bWaitingAtPatrol = true;
			PatrolWaitTimer  = PP.WaitTime;
		}
		else
		{
			NeuralController->NeuralMoveTo(PP.Location, ActiveConfig->MovementProfile.AcceptanceRadius);
		}
	}
	else if (ActiveConfig->bRandomWanderIfNoPatrol)
	{
		RequestWander();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: INVESTIGATING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateInvestigating(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.PatrolSpeed;
	}

	NeuralController->NeuralMoveTo(InvestigateLocation, ActiveConfig->MovementProfile.AcceptanceRadius);
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: ALERTED
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateAlerted(float DeltaTime)
{
	// Brief pause + look-around before entering engage
	// Transitions happen in OnDecisionTick once a target is confirmed
	if (NeuralController.IsValid())
	{
		NeuralController->NeuralStopMovement();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: ENGAGING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateEngaging(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	AActor* Target = GetCurrentTarget();
	if (!Target)
	{
		SetNeuralState(ENeuralState::Searching);
		return;
	}

	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.CombatSpeed;
	}

	NeuralController->NeuralSetFocus(Target);

	const FVector TargetLoc   = Target->GetActorLocation();
	const FVector SelfLoc     = OwnerPawn->GetActorLocation();
	const float   DistToTarget = FVector::Dist(SelfLoc, TargetLoc);

	// Too close — retreat
	if (DistToTarget < ActiveConfig->MovementProfile.MinEngageDistance)
	{
		if (ActiveConfig->HealthProfile.bRetreatOnLowHealth || HasTag(NeuralTag_Status_Suppressed))
		{
			ForceRetreat();
			return;
		}
	}

	// Use tactical probe best spot if available, else move directly to target
	if (BestProbe.bNavValid)
	{
		NeuralController->NeuralMoveTo(BestProbe.WorldLocation, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
	else
	{
		// Advance toward target's last known location
		const FVector LastKnown = GetLastKnownTargetLocation();
		NeuralController->NeuralMoveTo(LastKnown, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: STRAFING (Orbit-Strafe flagship behavior)
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateStrafing(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	AActor* Target = GetCurrentTarget();
	if (!Target)
	{
		SetNeuralState(ENeuralState::Searching);
		return;
	}

	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.CombatSpeed;
	}

	NeuralController->NeuralSetFocus(Target);

	RunOrbitStrafe(Target, DeltaTime);

	// ── Randomly flip orbit direction ─────────────────────────────────────
	OrbitFlipTimer += DeltaTime;
	if (OrbitFlipTimer > 3.f)
	{
		OrbitFlipTimer = 0.f;
		if (FMath::FRand() < ActiveConfig->MovementProfile.OrbitDirectionFlipChance)
		{
			OrbitDirection *= -1.f;
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: SUPPRESSED
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateSuppressed(float DeltaTime)
{
	// Crouch / take cover — use tactical probe cover result
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	AActor* Target = GetCurrentTarget();
	if (!Target) { SetNeuralState(ENeuralState::Searching); return; }

	NeuralController->NeuralSetFocus(Target);

	// Move to cover if probe is cover-valid (no LoS = good cover)
	if (BestProbe.bNavValid && !BestProbe.bHasLoS)
	{
		NeuralController->NeuralMoveTo(BestProbe.WorldLocation, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: RETREATING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateRetreating(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.SprintSpeed;
	}

	if (InvestigateLocation != FVector::ZeroVector)
	{
		NeuralController->NeuralMoveTo(InvestigateLocation, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE: SEARCHING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ExecuteStateSearching(float DeltaTime)
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	SearchTimer += DeltaTime;
	if (SearchTimer >= ActiveConfig->DecisionProfile.SearchDuration)
	{
		// Give up searching
		SearchTimer = 0.f;
		SightLossTimer = -1.f;
		RemoveNeuralTag(NeuralTag_Status_Alert);
		SetNeuralState(ENeuralState::Patrolling);
		return;
	}

	if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
	{
		Char->GetCharacterMovement()->MaxWalkSpeed = ActiveConfig->MovementProfile.PatrolSpeed;
	}

	// Move to last known location
	const FVector LastKnown = GetLastKnownTargetLocation();
	if (LastKnown != FVector::ZeroVector)
	{
		NeuralController->NeuralMoveTo(LastKnown, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  STATE TRANSITION
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::SetNeuralState(ENeuralState NewState)
{
	if (NewState == CurrentState) return;

	PreviousState = CurrentState;
	OnStateExited(CurrentState);

	CurrentState = NewState;
	OnStateEntered(NewState);

	OnStateChanged.Broadcast(PreviousState, CurrentState);

	// Notify interface
	if (INeuralNativeInterface* NI = Cast<INeuralNativeInterface>(OwnerPawn.Get()))
	{
		NI->Execute_OnNeuralStateChanged(OwnerPawn.Get(), PreviousState, CurrentState);
	}

	// Reset search timer when entering search
	if (NewState == ENeuralState::Searching)
	{
		SearchTimer = 0.f;
	}

	// Tag management
	RemoveNeuralTag(NeuralTag_Combat_Strafing);
	RemoveNeuralTag(NeuralTag_Combat_Advancing);
	RemoveNeuralTag(NeuralTag_Combat_Retreating);
	RemoveNeuralTag(NeuralTag_Combat_TakingCover);

	switch (NewState)
	{
	case ENeuralState::Strafing:   AddNeuralTag(NeuralTag_Combat_Strafing);   break;
	case ENeuralState::Engaging:   AddNeuralTag(NeuralTag_Combat_Advancing);  break;
	case ENeuralState::Retreating: AddNeuralTag(NeuralTag_Combat_Retreating); break;
	case ENeuralState::Suppressed: AddNeuralTag(NeuralTag_Combat_TakingCover); break;
	case ENeuralState::Dead:       AddNeuralTag(NeuralTag_Status_Dead);        break;
	default: break;
	}

	UE_LOG(LogNeuralNative, Verbose, TEXT("[NeuralNative] %s — State: %s → %s"),
		*GetNameSafe(GetOwner()),
		*UEnum::GetValueAsString(PreviousState),
		*UEnum::GetValueAsString(CurrentState));
}

// ─────────────────────────────────────────────────────────────────────────────
//  PATROL HELPERS
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::AdvancePatrolPoint()
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (ActiveConfig->PatrolPoints.Num() == 0) return;

	CurrentPatrolIndex = (CurrentPatrolIndex + 1) % ActiveConfig->PatrolPoints.Num();
}

bool UNeuralNativeBrainComponent::IsAtPatrolPoint() const
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!OwnerPawn.IsValid() || ActiveConfig->PatrolPoints.Num() == 0) return false;

	const FVector& Target = ActiveConfig->PatrolPoints[CurrentPatrolIndex].Location;
	return FVector::Dist2D(OwnerPawn->GetActorLocation(), Target)
		< ActiveConfig->MovementProfile.AcceptanceRadius;
}

void UNeuralNativeBrainComponent::RequestWander()
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	if (!NeuralController.IsValid()) return;

	FVector WanderDest;
	if (UNeuralNativeTacticalLib::RandomNavMeshPointInRadius(
		this, SpawnLocation, ActiveConfig->WanderRadius, WanderDest))
	{
		NeuralController->NeuralMoveTo(WanderDest, ActiveConfig->MovementProfile.AcceptanceRadius);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  ORBIT STRAFE
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::RunOrbitStrafe(AActor* Threat, float DeltaTime)
{
	if (!NeuralController.IsValid() || !Threat || !OwnerPawn.IsValid()) return;

	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	const float OrbitSpeed  = 60.f; // degrees per second — tune in config in future
	const float AngleDelta  = OrbitSpeed * DeltaTime;

	const FVector OrbitPos = UNeuralNativeTacticalLib::ComputeOrbitPosition(
		OwnerPawn->GetActorLocation(),
		Threat->GetActorLocation(),
		ActiveConfig->MovementProfile.OrbitRadius,
		OrbitDirection,
		AngleDelta);

	FVector NavOrbitPos;
	if (UNeuralNativeTacticalLib::ProjectToNavMesh(this, OrbitPos, NavOrbitPos))
	{
		NeuralController->NeuralMoveTo(NavOrbitPos, ActiveConfig->MovementProfile.AcceptanceRadius * 0.5f);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  TACTICAL PROBES
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::RunTacticalProbes(AActor* Threat)
{
	if (!OwnerPawn.IsValid()) return;

	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	TArray<FNeuralTacticalProbe> Probes;

	// Score for cover when suppressed, otherwise score for attack positions
	const bool bWantCover = HasTag(NeuralTag_Status_Suppressed)
		|| CurrentState == ENeuralState::Retreating;

	UNeuralNativeTacticalLib::GenerateTacticalProbes(
		this,
		OwnerPawn->GetActorLocation(),
		Threat,
		ActiveConfig->DecisionProfile.TacticalProbeCount,
		ActiveConfig->MovementProfile.OrbitRadius,
		bWantCover,
		Probes);

	// Allow BP/subclass to score probes
	for (FNeuralTacticalProbe& Probe : Probes)
	{
		ScoreTacticalProbe(Probe, Threat);
	}

	UNeuralNativeTacticalLib::GetBestProbe(Probes, BestProbe);
}

void UNeuralNativeBrainComponent::ScoreTacticalProbe_Implementation(
	FNeuralTacticalProbe& Probe, AActor* Threat)
{
	// Default: no additional scoring — base scores from GenerateTacticalProbes are used
}

// ─────────────────────────────────────────────────────────────────────────────
//  ACTIVE SPHERE SCAN — finds targets without perception stimuli source
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::RunActiveScan()
{
	if (!OwnerPawn.IsValid() || !GetWorld()) return;

	const float Radius = ActiveFilter.ActiveScanRadius;
	const FVector Origin = OwnerPawn->GetActorLocation();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(OwnerPawn.Get());
	QueryParams.bTraceComplex = false;

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		Origin,
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(Radius),
		QueryParams);

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsValid(Candidate)) continue;

		float Weight = 0.f;
		if (!NeuralTargetPassesFilter(Candidate, ActiveFilter, OwnerPawn.Get(), Weight))
		{
			continue;
		}

		// LoS confirmation
		const FVector CandidateEyeLoc = Candidate->GetActorLocation() + FVector(0, 0, 64.f);
		const FVector SelfEyeLoc      = Origin + FVector(0, 0, 64.f);

		if (!UNeuralNativeTacticalLib::NeuralLoSCheck(this, SelfEyeLoc, CandidateEyeLoc, OwnerPawn.Get()))
		{
			// No LoS — still store in memory with reduced threat and bVisible=false
			UpdateMemoryRecord(Candidate, false, Candidate->GetActorLocation(), Weight * 0.3f);
			continue;
		}

		UpdateMemoryRecord(Candidate, true, Candidate->GetActorLocation(), Weight);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  PERCEPTION CALLBACK (routed from ANeuralNativeAIController)
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::HandleSenseUpdate(AActor* SensedActor, FAIStimulus Stimulus)
{
	if (!IsValid(SensedActor) || !OwnerPawn.IsValid()) return;

	float Weight = 0.f;
	const bool bPassesFilter = NeuralTargetPassesFilter(
		SensedActor, ActiveFilter, OwnerPawn.Get(), Weight);

	const bool bWasSuccessful = Stimulus.WasSuccessfullySensed();

	if (bPassesFilter)
	{
		if (bWasSuccessful)
		{
			// Seen / heard / felt
			const FVector StimulusLoc = Stimulus.StimulusLocation.IsZero()
				? SensedActor->GetActorLocation()
				: Stimulus.StimulusLocation;

			UpdateMemoryRecord(SensedActor, true, StimulusLoc, Weight);
			OnSenseEvent.Broadcast(ENeuralSenseResult::SightGained);
		}
		else
		{
			// Lost stimulus — update memory as not visible but keep last known location
			if (FNeuralMemoryRecord* Record = FindOrCreateMemoryRecord(SensedActor))
			{
				Record->bCurrentlyVisible = false;
			}
			OnSenseEvent.Broadcast(ENeuralSenseResult::SightLost);
		}
	}
	else
	{
		// Sensed something that doesn't pass filter — still log in memory with low threat
		// (used for awareness / team coordination)
		if (bWasSuccessful)
		{
			UpdateMemoryRecord(SensedActor, false, SensedActor->GetActorLocation(), 0.1f);
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  MEMORY SYSTEM
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::UpdateMemoryRecord(
	AActor* Actor, bool bVisible, const FVector& Location, float ThreatScore)
{
	if (!IsValid(Actor)) return;

	FNeuralMemoryRecord* Record = FindOrCreateMemoryRecord(Actor);
	if (!Record) return;

	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	const float Now = GetWorld()->GetTimeSeconds();

	Record->Actor              = Actor;
	Record->LastKnownLocation  = Location;
	Record->bCurrentlyVisible  = bVisible;
	Record->ThreatScore        = ThreatScore;

	if (bVisible)
	{
		Record->LastConfirmedTime = Now;
		Record->ExpiryTime = (ActiveConfig->DecisionProfile.MemoryDuration > 0.f)
			? Now + ActiveConfig->DecisionProfile.MemoryDuration
			: 0.f;
	}
}

FNeuralMemoryRecord* UNeuralNativeBrainComponent::FindOrCreateMemoryRecord(AActor* Actor)
{
	for (FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (R.Actor == Actor) return &R;
	}
	FNeuralMemoryRecord& New = MemoryRecords.AddDefaulted_GetRef();
	New.Actor = Actor;
	return &New;
}

void UNeuralNativeBrainComponent::PurgeExpiredMemory()
{
	const float Now = GetWorld()->GetTimeSeconds();
	MemoryRecords.RemoveAll([Now](const FNeuralMemoryRecord& R)
	{
		return !R.IsValid() || R.IsExpired(Now);
	});

	// If primary target was purged, clear it
	if (PrimaryTarget.IsValid())
	{
		bool bFoundPrimary = false;
		for (const FNeuralMemoryRecord& R : MemoryRecords)
		{
			if (R.Actor == PrimaryTarget) { bFoundPrimary = true; break; }
		}
		if (!bFoundPrimary) PrimaryTarget.Reset();
	}
}

AActor* UNeuralNativeBrainComponent::SelectBestTarget() const
{
	AActor* Best       = nullptr;
	float   BestScore  = -1.f;
	const float Now    = IsValid(GetWorld()) ? GetWorld()->GetTimeSeconds() : 0.f;

	for (const FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (!R.IsValid() || R.IsExpired(Now)) continue;

		float Weight = 0.f;
		if (!NeuralTargetPassesFilter(R.Actor.Get(), ActiveFilter, OwnerPawn.Get(), Weight))
		{
			continue;
		}

		// Boost score for currently visible targets
		float Score = R.ThreatScore * Weight;
		if (R.bCurrentlyVisible) Score *= 2.f;

		// Prefer closer targets
		if (OwnerPawn.IsValid())
		{
			const float Dist = FVector::Dist(OwnerPawn->GetActorLocation(), R.LastKnownLocation);
			Score /= FMath::Max(1.f, Dist / 1000.f);
		}

		if (Score > BestScore)
		{
			BestScore = Score;
			Best      = R.Actor.Get();
		}
	}
	return Best;
}

// ─────────────────────────────────────────────────────────────────────────────
//  HEALTH MONITORING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::CheckHealthThresholds()
{
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	const float HP = GetOwnerHealthPercent();
	if (HP <= 0.f) return; // Already dead check handled externally

	if (!bLowHealthFired && HP <= ActiveConfig->HealthProfile.LowHealthThreshold)
	{
		bLowHealthFired = true;
		OnLowHealth.Broadcast(HP);
		AddNeuralTag(NeuralTag_Event_LowHealth);

		if (ActiveConfig->HealthProfile.bRetreatOnLowHealth && GetCurrentTarget())
		{
			ForceRetreat();
		}
	}

	if (!bEnrageFired && ActiveConfig->HealthProfile.bEnrageOnCritical
		&& HP <= ActiveConfig->HealthProfile.EnrageThreshold)
	{
		bEnrageFired = true;
		OnEnraged.Broadcast();
		AddNeuralTag(NeuralTag_Status_Enraged);

		// Speed boost on enrage
		if (ACharacter* Char = Cast<ACharacter>(OwnerPawn.Get()))
		{
			Char->GetCharacterMovement()->MaxWalkSpeed *= 1.5f;
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  PUBLIC API — Control Functions
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::ForceSetTarget(AActor* NewTarget)
{
	if (!IsValid(NewTarget)) return;
	UpdateMemoryRecord(NewTarget, true, NewTarget->GetActorLocation(), 2.f);
	PrimaryTarget = NewTarget;
	OnTargetAcquired.Broadcast(NewTarget);

	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	const bool bWantStrafe = FMath::FRand() < ActiveConfig->MovementProfile.StrafeChance;
	SetNeuralState(bWantStrafe ? ENeuralState::Strafing : ENeuralState::Engaging);
}

void UNeuralNativeBrainComponent::ForceRetreat(FVector RetreatDestination)
{
	if (OwnerPawn.IsValid() && RetreatDestination.IsZero())
	{
		// Auto-compute retreat point away from threat
		AActor* Target = GetCurrentTarget();
		if (Target)
		{
			const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
			FVector RetreatPt;
			if (UNeuralNativeTacticalLib::FindRetreatPoint(
				this,
				OwnerPawn->GetActorLocation(),
				Target->GetActorLocation(),
				ActiveConfig->MovementProfile.OrbitRadius * 2.f,
				8,
				RetreatPt))
			{
				InvestigateLocation = RetreatPt;
			}
		}
	}
	else
	{
		InvestigateLocation = RetreatDestination;
	}
	SetNeuralState(ENeuralState::Retreating);
}

void UNeuralNativeBrainComponent::ForceInvestigate(FVector Location)
{
	InvestigateLocation = Location;
	SetNeuralState(ENeuralState::Investigating);
}

void UNeuralNativeBrainComponent::BroadcastSquadAlert(AActor* ThreatActor)
{
	if (!IsValid(ThreatActor) || !OwnerPawn.IsValid()) return;

	// Overlap nearby friendlies and tell their brains about the threat
	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(OwnerPawn.Get());

	GetWorld()->OverlapMultiByChannel(
		Overlaps,
		OwnerPawn->GetActorLocation(),
		FQuat::Identity,
		ECC_Pawn,
		FCollisionShape::MakeSphere(3000.f),
		Params);

	for (const FOverlapResult& R : Overlaps)
	{
		if (AActor* Other = R.GetActor())
		{
			if (UNeuralNativeBrainComponent* OtherBrain =
				Other->FindComponentByClass<UNeuralNativeBrainComponent>())
			{
				// Pass threat knowledge to squad mates
				OtherBrain->UpdateMemoryRecord(
					ThreatActor, false, ThreatActor->GetActorLocation(), 1.f);
				OtherBrain->AddNeuralTag(NeuralTag_Status_Alert);
			}
		}
	}
}

void UNeuralNativeBrainComponent::NotifyTookDamage(float DamageAmount, AActor* DamageInstigator)
{
	if (IsValid(DamageInstigator))
	{
		UpdateMemoryRecord(DamageInstigator, false, DamageInstigator->GetActorLocation(), 1.5f);
		AddNeuralTag(NeuralTag_Event_TakingFire);
		OnSenseEvent.Broadcast(ENeuralSenseResult::Touched);

		if (CurrentState == ENeuralState::Idle || CurrentState == ENeuralState::Patrolling)
		{
			AddNeuralTag(NeuralTag_Status_Alert);
			SetNeuralState(ENeuralState::Alerted);
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  TAG API
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::AddNeuralTag(FGameplayTag Tag)
{
	if (Tag.IsValid()) RuntimeTags.AddTag(Tag);
}

void UNeuralNativeBrainComponent::RemoveNeuralTag(FGameplayTag Tag)
{
	if (Tag.IsValid()) RuntimeTags.RemoveTag(Tag);
}

bool UNeuralNativeBrainComponent::HasTag(FGameplayTag Tag) const
{
	return RuntimeTags.HasTag(Tag);
}

// ─────────────────────────────────────────────────────────────────────────────
//  QUERY API
// ─────────────────────────────────────────────────────────────────────────────
AActor* UNeuralNativeBrainComponent::GetCurrentTarget() const
{
	return PrimaryTarget.IsValid() ? PrimaryTarget.Get() : nullptr;
}

FVector UNeuralNativeBrainComponent::GetLastKnownTargetLocation() const
{
	if (!PrimaryTarget.IsValid()) return FVector::ZeroVector;
	for (const FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (R.Actor == PrimaryTarget) return R.LastKnownLocation;
	}
	return PrimaryTarget->GetActorLocation();
}

bool UNeuralNativeBrainComponent::HasLineOfSightToTarget() const
{
	if (!PrimaryTarget.IsValid() || !OwnerPawn.IsValid()) return false;
	for (const FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (R.Actor == PrimaryTarget) return R.bCurrentlyVisible;
	}
	return false;
}

float UNeuralNativeBrainComponent::GetOwnerHealthPercent() const
{
	if (!OwnerPawn.IsValid()) return 0.f;
	if (const INeuralNativeInterface* NI = Cast<INeuralNativeInterface>(OwnerPawn.Get()))
	{
		return NI->Execute_GetHealthPercent(OwnerPawn.Get());
	}
	return 1.f; // Assume full health if no interface
}

TArray<AActor*> UNeuralNativeBrainComponent::GetAllMemoryActors() const
{
	TArray<AActor*> Out;
	for (const FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (R.IsValid()) Out.Add(R.Actor.Get());
	}
	return Out;
}

TArray<AActor*> UNeuralNativeBrainComponent::GetAllValidTargets() const
{
	TArray<AActor*> Out;
	for (const FNeuralMemoryRecord& R : MemoryRecords)
	{
		if (!R.IsValid()) continue;
		float Weight = 0.f;
		if (NeuralTargetPassesFilter(R.Actor.Get(), ActiveFilter, OwnerPawn.Get(), Weight))
		{
			Out.Add(R.Actor.Get());
		}
	}
	return Out;
}

// ─────────────────────────────────────────────────────────────────────────────
//  TARGET FILTER RUNTIME API
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::RebuildActiveFilter()
{
	if (bOverrideTargetFilter)
	{
		ActiveFilter = InstanceTargetFilter;
	}
	else
	{
		const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
		ActiveFilter = ActiveConfig->TargetFilter;
	}
}

const FNeuralTargetFilter& UNeuralNativeBrainComponent::GetFilterRef() const
{
	return ActiveFilter;
}

FNeuralTargetFilter UNeuralNativeBrainComponent::GetActiveTargetFilter() const
{
	return ActiveFilter;
}

bool UNeuralNativeBrainComponent::WouldTargetActor(AActor* Candidate) const
{
	float W = 0.f;
	return NeuralTargetPassesFilter(Candidate, ActiveFilter, OwnerPawn.Get(), W);
}

void UNeuralNativeBrainComponent::ForceScanForTargets()
{
	ActiveScanTimer = ActiveFilter.ActiveScanInterval; // Forces immediate scan next tick
	RunActiveScan();
}

void UNeuralNativeBrainComponent::AddTargetActorTag(FName TagName, float ThreatWeight)
{
	bOverrideTargetFilter = true;
	FNeuralActorTagFilter NewFilter;
	NewFilter.TagName               = TagName;
	NewFilter.bEnabled              = true;
	NewFilter.ThreatWeightMultiplier = ThreatWeight;
	ActiveFilter.ActorTagFilters.Add(NewFilter);
}

void UNeuralNativeBrainComponent::RemoveTargetActorTag(FName TagName)
{
	ActiveFilter.ActorTagFilters.RemoveAll([&TagName](const FNeuralActorTagFilter& F)
	{
		return F.TagName == TagName;
	});
}

void UNeuralNativeBrainComponent::SetTargetActorTag(FName TagName, float ThreatWeight)
{
	bOverrideTargetFilter = true;
	ActiveFilter.ActorTagFilters.Empty();
	AddTargetActorTag(TagName, ThreatWeight);
}

void UNeuralNativeBrainComponent::AddTargetClassName(const FString& ClassName, float ThreatWeight)
{
	bOverrideTargetFilter = true;
	FNeuralClassFilter NewFilter;
	NewFilter.ClassName              = ClassName;
	NewFilter.bEnabled               = true;
	NewFilter.ThreatWeightMultiplier = ThreatWeight;
	ActiveFilter.ClassNameFilters.Add(NewFilter);
}

void UNeuralNativeBrainComponent::AddTargetGameplayTag(FGameplayTag Tag, float ThreatWeight)
{
	if (!Tag.IsValid()) return;
	bOverrideTargetFilter = true;
	FNeuralGameplayTagFilter NewFilter;
	NewFilter.RequiredTag            = Tag;
	NewFilter.bEnabled               = true;
	NewFilter.ThreatWeightMultiplier = ThreatWeight;
	ActiveFilter.GameplayTagFilters.Add(NewFilter);
}

void UNeuralNativeBrainComponent::AddIgnoredActor(AActor* IgnoredActor)
{
	if (IsValid(IgnoredActor))
	{
		bOverrideTargetFilter = true;
		ActiveFilter.IgnoredActors.AddUnique(TSoftObjectPtr<AActor>(IgnoredActor));
	}
}

// ─────────────────────────────────────────────────────────────────────────────
//  DEBUG DRAWING
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeBrainComponent::DrawDebugSenses() const
{
#if ENABLE_DRAW_DEBUG
	if (!OwnerPawn.IsValid()) return;
	const UNeuralNativeConfig* ActiveConfig = Config ? Config.Get() : FallbackConfig.Get();
	const FVector Loc = OwnerPawn->GetActorLocation();
	const FColor SightColor = HasLineOfSightToTarget() ? FColor::Red : FColor::Yellow;

	DrawDebugSphere(GetWorld(), Loc, ActiveConfig->SightProfile.SightRadius,
		16, SightColor, false, -1.f, 0, 1.5f);
	DrawDebugSphere(GetWorld(), Loc, ActiveFilter.ActiveScanRadius,
		16, FColor::Cyan, false, -1.f, 0, 0.5f);

	if (AActor* Target = GetCurrentTarget())
	{
		DrawDebugLine(GetWorld(), Loc, GetLastKnownTargetLocation(),
			FColor::Orange, false, -1.f, 0, 2.f);
	}
#endif
}

void UNeuralNativeBrainComponent::DrawDebugProbes() const
{
#if ENABLE_DRAW_DEBUG
	if (BestProbe.bNavValid)
	{
		DrawDebugSphere(GetWorld(), BestProbe.WorldLocation, 40.f, 8,
			BestProbe.bHasLoS ? FColor::Red : FColor::Green, false, -1.f, 0, 3.f);
	}
#endif
}

void UNeuralNativeBrainComponent::DrawDebugStateLabel() const
{
#if ENABLE_DRAW_DEBUG
	if (!OwnerPawn.IsValid()) return;
	const FVector LabelLoc = OwnerPawn->GetActorLocation() + FVector(0, 0, 120.f);
	DrawDebugString(GetWorld(), LabelLoc,
		FString::Printf(TEXT("[NN] %s"), *UEnum::GetValueAsString(CurrentState)),
		nullptr, FColor::White, -1.f, true, 1.f);
#endif
}
