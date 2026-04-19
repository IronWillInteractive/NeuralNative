// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible

#include "NeuralNativeTacticalLib.h"
#include "NavigationSystem.h"
#include "NavMesh/RecastNavMesh.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"

// ─────────────────────────────────────────────────────────────────────────────
//  ORBIT POSITION — Smooth circular movement around a pivot
// ─────────────────────────────────────────────────────────────────────────────
FVector UNeuralNativeTacticalLib::ComputeOrbitPosition(
	const FVector& SelfLocation,
	const FVector& ThreatLocation,
	float OrbitRadius,
	float Direction,
	float AngleDeltaDeg)
{
	// Current angle of AI relative to threat
	const FVector ToSelf = SelfLocation - ThreatLocation;
	const float CurrentAngleRad = FMath::Atan2(ToSelf.Y, ToSelf.X);

	// Advance angle
	const float DeltaRad   = FMath::DegreesToRadians(AngleDeltaDeg) * Direction;
	const float NewAngleRad = CurrentAngleRad + DeltaRad;

	// New position at orbit radius
	const FVector NewOffset(
		FMath::Cos(NewAngleRad) * OrbitRadius,
		FMath::Sin(NewAngleRad) * OrbitRadius,
		0.f);

	return ThreatLocation + NewOffset;
}

// ─────────────────────────────────────────────────────────────────────────────
//  STRAFE VECTOR — Simple left/right perpendicular to threat
// ─────────────────────────────────────────────────────────────────────────────
FVector UNeuralNativeTacticalLib::ComputeStrafeVector(
	const FVector& SelfLocation,
	const FVector& ThreatLocation,
	float Direction,
	float StrafeDistance)
{
	const FVector ToThreat    = (ThreatLocation - SelfLocation).GetSafeNormal2D();
	const FVector Perp        = FVector::CrossProduct(ToThreat, FVector::UpVector) * Direction;
	return SelfLocation + (Perp * StrafeDistance);
}

// ─────────────────────────────────────────────────────────────────────────────
//  TACTICAL PROBE CLUSTER
//  Generates a ring of scored candidate positions around CenterLocation.
// ─────────────────────────────────────────────────────────────────────────────
void UNeuralNativeTacticalLib::GenerateTacticalProbes(
	const UObject* WorldContext,
	const FVector& CenterLocation,
	AActor* ThreatActor,
	int32 ProbeCount,
	float ProbeRadius,
	bool bScoreForCover,
	TArray<FNeuralTacticalProbe>& OutProbes)
{
	OutProbes.Empty();
	if (!IsValid(WorldContext) || ProbeCount <= 0) return;

	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World) return;

	const FVector ThreatLoc = IsValid(ThreatActor)
		? ThreatActor->GetActorLocation()
		: CenterLocation + FVector(500, 0, 0);

	const float AngleStep = 360.f / static_cast<float>(ProbeCount);

	for (int32 i = 0; i < ProbeCount; ++i)
	{
		const float AngleDeg = AngleStep * static_cast<float>(i);
		const float AngleRad = FMath::DegreesToRadians(AngleDeg);

		FVector CandidateWorld(
			CenterLocation.X + FMath::Cos(AngleRad) * ProbeRadius,
			CenterLocation.Y + FMath::Sin(AngleRad) * ProbeRadius,
			CenterLocation.Z);

		FNeuralTacticalProbe Probe;
		Probe.WorldLocation = CandidateWorld;

		// ── NavMesh projection ────────────────────────────────────────────
		FVector NavPoint;
		Probe.bNavValid = ProjectToNavMesh(WorldContext, CandidateWorld, NavPoint, 200.f);
		if (Probe.bNavValid)
		{
			Probe.WorldLocation = NavPoint;
		}

		// ── LoS check to threat ───────────────────────────────────────────
		const FVector EyeOffset(0, 0, 60.f);
		Probe.bHasLoS = NeuralLoSCheck(
			WorldContext,
			Probe.WorldLocation + EyeOffset,
			ThreatLoc + EyeOffset,
			nullptr);

		// ── Scoring ───────────────────────────────────────────────────────
		float Score = 0.f;

		if (Probe.bNavValid)
		{
			Score += 10.f; // Valid nav = base bonus

			// Distance to threat scoring
			const float DistToThreat = FVector::Dist2D(Probe.WorldLocation, ThreatLoc);

			if (bScoreForCover)
			{
				// Higher score = further from threat AND no LoS (good hiding spot)
				Score += bScoreForCover && !Probe.bHasLoS ? 20.f : 0.f;
				Score += FMath::Clamp(DistToThreat / 1000.f, 0.f, 10.f);
			}
			else
			{
				// Higher score = closer to threat WITH LoS (good attack position)
				Score += Probe.bHasLoS ? 15.f : 0.f;
				Score += FMath::Clamp(1.f - (DistToThreat / 2000.f), 0.f, 1.f) * 10.f;
			}

			// Distance from AI (prefer not too far away)
			const float DistFromAI = FVector::Dist2D(Probe.WorldLocation, CenterLocation);
			Score -= FMath::Clamp(DistFromAI / ProbeRadius, 0.f, 1.f) * 5.f;
		}

		Probe.Score = Score;
		OutProbes.Add(Probe);
	}
}

bool UNeuralNativeTacticalLib::GetBestProbe(
	const TArray<FNeuralTacticalProbe>& Probes,
	FNeuralTacticalProbe& OutBest)
{
	const FNeuralTacticalProbe* Best = nullptr;
	float BestScore = -FLT_MAX;

	for (const FNeuralTacticalProbe& P : Probes)
	{
		if (P.bNavValid && P.Score > BestScore)
		{
			BestScore = P.Score;
			Best      = &P;
		}
	}

	if (Best)
	{
		OutBest = *Best;
		return true;
	}
	return false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  RETREAT POINT
// ─────────────────────────────────────────────────────────────────────────────
bool UNeuralNativeTacticalLib::FindRetreatPoint(
	const UObject* WorldContext,
	const FVector& SelfLocation,
	const FVector& ThreatLocation,
	float RetreatDistance,
	int32 TestCount,
	FVector& OutRetreatLocation)
{
	const FVector AwayDir = (SelfLocation - ThreatLocation).GetSafeNormal2D();
	const float AngleRange = 120.f; // Search 120° arc behind AI

	for (int32 i = 0; i < TestCount; ++i)
	{
		const float T = static_cast<float>(i) / FMath::Max(1, TestCount - 1);
		const float AngleDeg  = FMath::Lerp(-AngleRange * 0.5f, AngleRange * 0.5f, T);
		const FVector Rotated = AwayDir.RotateAngleAxis(AngleDeg, FVector::UpVector);
		const FVector Candidate = SelfLocation + Rotated * RetreatDistance;

		FVector NavPoint;
		if (ProjectToNavMesh(WorldContext, Candidate, NavPoint))
		{
			OutRetreatLocation = NavPoint;
			return true;
		}
	}
	return false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  FLANK POINT
// ─────────────────────────────────────────────────────────────────────────────
bool UNeuralNativeTacticalLib::FindFlankPoint(
	const UObject* WorldContext,
	const FVector& SelfLocation,
	const FVector& ThreatLocation,
	float FlankDistance,
	FVector& OutFlankLocation)
{
	const FVector ToThreat = (ThreatLocation - SelfLocation).GetSafeNormal2D();
	const FVector Right    = FVector::CrossProduct(ToThreat, FVector::UpVector);

	// Try right flank first, then left
	const TArray<FVector> Candidates =
	{
		ThreatLocation + Right  * FlankDistance,
		ThreatLocation - Right  * FlankDistance,
		ThreatLocation + Right  * FlankDistance * 0.5f,
		ThreatLocation - Right  * FlankDistance * 0.5f,
	};

	for (const FVector& C : Candidates)
	{
		FVector NavPoint;
		if (ProjectToNavMesh(WorldContext, C, NavPoint))
		{
			// Ensure we have LoS to threat from this flank
			if (NeuralLoSCheck(WorldContext, NavPoint + FVector(0,0,60), ThreatLocation + FVector(0,0,60)))
			{
				OutFlankLocation = NavPoint;
				return true;
			}
		}
	}
	return false;
}

// ─────────────────────────────────────────────────────────────────────────────
//  NAV UTILS
// ─────────────────────────────────────────────────────────────────────────────
bool UNeuralNativeTacticalLib::ProjectToNavMesh(
	const UObject* WorldContext,
	const FVector& WorldPoint,
	FVector& OutProjectedPoint,
	float Extent)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World) return false;

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys) return false;

	FNavLocation NavLoc;
	const bool bSuccess = NavSys->ProjectPointToNavigation(
		WorldPoint, NavLoc, FVector(Extent, Extent, Extent));

	if (bSuccess)
	{
		OutProjectedPoint = NavLoc.Location;
	}
	return bSuccess;
}

bool UNeuralNativeTacticalLib::RandomNavMeshPointInRadius(
	const UObject* WorldContext,
	const FVector& Origin,
	float Radius,
	FVector& OutPoint)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World) return false;

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!NavSys) return false;

	FNavLocation NavLoc;
	const bool bSuccess = NavSys->GetRandomReachablePointInRadius(Origin, Radius, NavLoc);
	if (bSuccess)
	{
		OutPoint = NavLoc.Location;
	}
	return bSuccess;
}

// ─────────────────────────────────────────────────────────────────────────────
//  LINE OF SIGHT
// ─────────────────────────────────────────────────────────────────────────────
bool UNeuralNativeTacticalLib::NeuralLoSCheck(
	const UObject* WorldContext,
	const FVector& From,
	const FVector& To,
	const AActor* IgnoreActor)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull);
	if (!World) return false;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(NeuralLoS), false);
	if (IgnoreActor) Params.AddIgnoredActor(IgnoreActor);
	Params.bTraceComplex = false;

	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(
		Hit, From, To, ECC_Visibility, Params);

	return !bHit; // No hit = clear LoS
}
