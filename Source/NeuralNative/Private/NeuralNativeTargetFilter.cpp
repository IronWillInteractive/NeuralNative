// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeTargetFilter.cpp
// Implementation of the target filter evaluation function.

#include "NeuralNativeTargetFilter.h"
#include "NeuralNativeBrainComponent.h"
#include "NeuralNativeInterface.h"
#include "GameplayTagAssetInterface.h"
#include "GenericTeamAgentInterface.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Controller.h"

bool NeuralTargetPassesFilter(
	const AActor* Candidate,
	const FNeuralTargetFilter& Filter,
	const AActor* SelfActor,
	float& OutWeight)
{
	OutWeight = 0.f;

	// ── Null & Self guard ─────────────────────────────────────────────────────
	if (!IsValid(Candidate) || Candidate == SelfActor)
	{
		return false;
	}

	// ── Excluded actor instance check ─────────────────────────────────────────
	for (const TSoftObjectPtr<AActor>& IgnoredRef : Filter.IgnoredActors)
	{
		if (IgnoredRef.IsValid() && IgnoredRef.Get() == Candidate)
		{
			return false;
		}
	}

	// ── Excluded actor tags check ─────────────────────────────────────────────
	for (const FName& ExTag : Filter.ExcludedActorTags)
	{
		if (Candidate->ActorHasTag(ExTag))
		{
			return false;
		}
	}

	// ── Distance pre-filter ───────────────────────────────────────────────────
	if (Filter.MaxAcquisitionDistance > 0.f && IsValid(SelfActor))
	{
		const float DistSq = FVector::DistSquared(
			SelfActor->GetActorLocation(),
			Candidate->GetActorLocation());
		if (DistSq > FMath::Square(Filter.MaxAcquisitionDistance))
		{
			return false;
		}
	}

	// ── Living check ──────────────────────────────────────────────────────────
	if (Filter.bRequireLiving)
	{
		if (const INeuralNativeInterface* NI = Cast<INeuralNativeInterface>(Candidate))
		{
			if (NI->GetHealthPercent() <= 0.f)
			{
				return false;
			}
		}
		// If actor doesn't implement interface, we let it pass — no health to check
	}

	// ── Hostile team check ────────────────────────────────────────────────────
	if (Filter.bOnlyTargetHostileTeams && IsValid(SelfActor))
	{
		// Check via controller team agent if this is a pawn
		const APawn* CandidatePawn = Cast<APawn>(Candidate);
		if (CandidatePawn)
		{
			if (const IGenericTeamAgentInterface* SelfTeam =
				Cast<IGenericTeamAgentInterface>(SelfActor->GetInstigatorController()))
			{
				if (const AController* CandidateCtrl = CandidatePawn->GetController())
				{
					ETeamAttitude::Type Attitude =
						SelfTeam->GetTeamAttitudeTowards(*CandidateCtrl);
					if (Attitude != ETeamAttitude::Hostile)
					{
						return false;
					}
				}
			}
		}
		// If team check can't be performed (no controller / interface), fall through
	}

	// ─────────────────────────────────────────────────────────────────────────
	//  FILTER EVALUATION
	//  Collect all results, then apply MatchMode
	// ─────────────────────────────────────────────────────────────────────────

	bool bAnyPassed = false;
	bool bAllPassed = true;
	int32 NumEnabledFilters = 0;

	// ── Actor Tag filters ─────────────────────────────────────────────────────
	for (const FNeuralActorTagFilter& TagFilter : Filter.ActorTagFilters)
	{
		if (!TagFilter.bEnabled) continue;
		NumEnabledFilters++;

		if (Candidate->ActorHasTag(TagFilter.TagName))
		{
			OutWeight += TagFilter.ThreatWeightMultiplier;
			bAnyPassed = true;
		}
		else
		{
			bAllPassed = false;
		}
	}

	// ── Class name filters ────────────────────────────────────────────────────
	for (const FNeuralClassFilter& ClassFilter : Filter.ClassNameFilters)
	{
		if (!ClassFilter.bEnabled) continue;
		NumEnabledFilters++;

		const FString CandidateClassName = Candidate->GetClass()->GetName();
		// Partial match — "PlayerChar" matches "BP_PlayerCharacter_C"
		if (CandidateClassName.Contains(ClassFilter.ClassName, ESearchCase::IgnoreCase))
		{
			OutWeight += ClassFilter.ThreatWeightMultiplier;
			bAnyPassed = true;
		}
		else
		{
			bAllPassed = false;
		}
	}

	// ── Gameplay Tag filters ──────────────────────────────────────────────────
	for (const FNeuralGameplayTagFilter& GPTagFilter : Filter.GameplayTagFilters)
	{
		if (!GPTagFilter.bEnabled || !GPTagFilter.RequiredTag.IsValid()) continue;
		NumEnabledFilters++;

		bool bTagFound = false;

		// Check IGameplayTagAssetInterface on the actor
		if (const IGameplayTagAssetInterface* TagAsset =
			Cast<IGameplayTagAssetInterface>(Candidate))
		{
			bTagFound = TagAsset->HasMatchingGameplayTag(GPTagFilter.RequiredTag);
		}

		// Also check any NeuralNativeBrainComponent on the target
		if (!bTagFound)
		{
			if (const UNeuralNativeBrainComponent* TargetBrain =
				Candidate->FindComponentByClass<UNeuralNativeBrainComponent>())
			{
				bTagFound = TargetBrain->HasTag(GPTagFilter.RequiredTag);
			}
		}

		if (bTagFound)
		{
			OutWeight += GPTagFilter.ThreatWeightMultiplier;
			bAnyPassed = true;
		}
		else
		{
			bAllPassed = false;
		}
	}

	// ── No filters defined → accept everything (open mode) ───────────────────
	if (NumEnabledFilters == 0)
	{
		OutWeight = 1.0f;
		return true;
	}

	// ── Apply match mode ──────────────────────────────────────────────────────
	switch (Filter.MatchMode)
	{
	case ENeuralTargetMatchMode::MatchAny:
		return bAnyPassed;
	case ENeuralTargetMatchMode::MatchAll:
		return bAllPassed && bAnyPassed;
	}

	return false;
}
