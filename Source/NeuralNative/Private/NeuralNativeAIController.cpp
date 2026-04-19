// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible

#include "NeuralNativeAIController.h"
#include "NeuralNativeBrainComponent.h"
#include "NeuralNativeConfig.h"
#include "NeuralNativeTags.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Damage.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// ─────────────────────────────────────────────────────────────────────────────
ANeuralNativeAIController::ANeuralNativeAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// ── Bake Perception in constructor — no editor setup needed ───────────────
	NeuralPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("NeuralPerception"));
	SetPerceptionComponent(*NeuralPerceptionComp);

	// Sight — will be configured from UNeuralNativeConfig at runtime
	SightConfig  = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius                        = 2000.f;
	SightConfig->LoseSightRadius                    = 2500.f;
	SightConfig->PeripheralVisionAngleDegrees       = 70.f;
	SightConfig->SetMaxAge(8.f);
	SightConfig->DetectionByAffiliation.bDetectEnemies    = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals   = false;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;
	NeuralPerceptionComp->ConfigureSense(*SightConfig);
	NeuralPerceptionComp->SetDominantSense(SightConfig->GetSenseImplementation());

	// Hearing
	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange                           = 1500.f;
	HearingConfig->SetMaxAge(5.f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies    = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals   = true;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = true;
	NeuralPerceptionComp->ConfigureSense(*HearingConfig);

	// Damage sense (fires when the AI takes damage — instant alert)
	DamageConfig = CreateDefaultSubobject<UAISenseConfig_Damage>(TEXT("DamageConfig"));
	DamageConfig->SetMaxAge(5.f);
	NeuralPerceptionComp->ConfigureSense(*DamageConfig);

	// Default team — hostile to players
	TeamId = FGenericTeamId(1);

	bWantsPlayerState = false;
	PrimaryActorTick.bCanEverTick = true;
}

// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// Bind perception delegate
	if (NeuralPerceptionComp)
	{
		NeuralPerceptionComp->OnTargetPerceptionUpdated.AddDynamic(
			this, &ANeuralNativeAIController::HandlePerceptionUpdate);
	}

	// Let the brain configure us if already present
	if (UNeuralNativeBrainComponent* Brain = GetBrainComponent())
	{
		if (const UNeuralNativeConfig* Cfg = Brain->Config)
		{
			ConfigurePerception(Cfg);
		}
	}

	UE_LOG(LogTemp, Verbose, TEXT("[NeuralNative] Controller possessed: %s"), *GetNameSafe(InPawn));
}

// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::OnUnPossess()
{
	if (NeuralPerceptionComp)
	{
		NeuralPerceptionComp->OnTargetPerceptionUpdated.RemoveDynamic(
			this, &ANeuralNativeAIController::HandlePerceptionUpdate);
	}
	Super::OnUnPossess();
}

// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// ─────────────────────────────────────────────────────────────────────────────
//  PERCEPTION CONFIG — Called from BrainComponent after config asset is set
// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::ConfigurePerception(const UNeuralNativeConfig* Cfg)
{
	if (!Cfg || !NeuralPerceptionComp) return;

	// ── Sight ─────────────────────────────────────────────────────────────────
	if (SightConfig)
	{
		const FNeuralSightProfile& SP = Cfg->SightProfile;
		SightConfig->SightRadius                  = SP.SightRadius;
		SightConfig->LoseSightRadius              = SP.LoseSightRadius;
		SightConfig->PeripheralVisionAngleDegrees = SP.PeripheralVisionHalfAngle;
		SightConfig->SetMaxAge(SP.MaxAge);
		SightConfig->DetectionByAffiliation.bDetectEnemies    = SP.bDetectEnemies;
		SightConfig->DetectionByAffiliation.bDetectNeutrals   = SP.bDetectNeutrals;
		SightConfig->DetectionByAffiliation.bDetectFriendlies = SP.bDetectFriendlies;
		NeuralPerceptionComp->ConfigureSense(*SightConfig);
	}

	// ── Hearing ───────────────────────────────────────────────────────────────
	if (HearingConfig)
	{
		const FNeuralHearingProfile& HP = Cfg->HearingProfile;
		HearingConfig->HearingRange = HP.HearingRange;
		HearingConfig->DetectionByAffiliation.bDetectEnemies    = HP.bDetectEnemies;
		HearingConfig->DetectionByAffiliation.bDetectNeutrals   = HP.bDetectNeutrals;
		HearingConfig->DetectionByAffiliation.bDetectFriendlies = HP.bDetectFriendlies;
		NeuralPerceptionComp->ConfigureSense(*HearingConfig);
	}

	// Apply team from config
	if (Cfg->TeamTag == NeuralTag_Team_Friendly)
		TeamId = FGenericTeamId(0);
	else if (Cfg->TeamTag == NeuralTag_Team_Hostile)
		TeamId = FGenericTeamId(1);
	else
		TeamId = FGenericTeamId(255); // Neutral
}

// ─────────────────────────────────────────────────────────────────────────────
//  TEAM
// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::SetGenericTeamId(const FGenericTeamId& InTeamID)
{
	TeamId = InTeamID;
}

FGenericTeamId ANeuralNativeAIController::GetGenericTeamId() const
{
	return TeamId;
}

ETeamAttitude::Type ANeuralNativeAIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	if (const APawn* OtherPawn = Cast<APawn>(&Other))
	{
		if (const IGenericTeamAgentInterface* OtherTeamAgent =
			Cast<IGenericTeamAgentInterface>(OtherPawn->GetController()))
		{
			const FGenericTeamId OtherTeam = OtherTeamAgent->GetGenericTeamId();

			// Same team = Friendly
			if (OtherTeam == TeamId) return ETeamAttitude::Friendly;

			// No team (255) = Neutral
			if (OtherTeam == FGenericTeamId(255) || TeamId == FGenericTeamId(255))
				return ETeamAttitude::Neutral;

			// Different team = Hostile
			return ETeamAttitude::Hostile;
		}
	}
	return ETeamAttitude::Neutral;
}

// ─────────────────────────────────────────────────────────────────────────────
//  MOVEMENT HELPERS
// ─────────────────────────────────────────────────────────────────────────────
bool ANeuralNativeAIController::NeuralMoveTo(const FVector& Destination, float AcceptanceRadius)
{
	if (!GetPawn()) return false;

	FAIMoveRequest MoveReq(Destination);
	MoveReq.SetAcceptanceRadius(AcceptanceRadius);
	MoveReq.SetUsePathfinding(true);
	MoveReq.SetAllowPartialPath(true);
	MoveReq.SetProjectGoalLocation(true);

	const FPathFollowingRequestResult Result = MoveTo(MoveReq);
	return Result.Code != EPathFollowingRequestResult::Failed;
}

void ANeuralNativeAIController::NeuralStopMovement()
{
	StopMovement();
}

void ANeuralNativeAIController::NeuralSetFocus(AActor* FocusTarget)
{
	if (FocusTarget)
	{
		SetFocus(FocusTarget, EAIFocusPriority::Gameplay);
	}
}

void ANeuralNativeAIController::NeuralClearFocus()
{
	ClearFocus(EAIFocusPriority::Gameplay);
}

// ─────────────────────────────────────────────────────────────────────────────
//  BRAIN ACCESS
// ─────────────────────────────────────────────────────────────────────────────
UNeuralNativeBrainComponent* ANeuralNativeAIController::GetBrainComponent() const
{
	if (APawn* P = GetPawn())
	{
		return P->FindComponentByClass<UNeuralNativeBrainComponent>();
	}
	return nullptr;
}

// ─────────────────────────────────────────────────────────────────────────────
//  PERCEPTION DELEGATE — Route to BrainComponent
// ─────────────────────────────────────────────────────────────────────────────
void ANeuralNativeAIController::HandlePerceptionUpdate(AActor* Actor, FAIStimulus Stimulus)
{
	if (UNeuralNativeBrainComponent* Brain = GetBrainComponent())
	{
		Brain->HandleSenseUpdate(Actor, Stimulus);
	}
}
