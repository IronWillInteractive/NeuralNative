// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeTacticalLib.h
// Pure static function library for tactical movement math.
// Replaces EQS for the vast majority of combat positioning needs.
// No state, no UObject overhead. Fast. Blueprint-accessible.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NeuralNativeTypes.h"
#include "NeuralNativeTacticalLib.generated.h"

UCLASS(meta = (DisplayName = "NeuralNative Tactical Library"))
class NEURALNATIVE_API UNeuralNativeTacticalLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ─────────────────────────────────────────────────────────────────────────
	//  ORBIT STRAFE
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Compute the next orbit position around a threat.
	 * Call every tick during the Strafing state.
	 * @param SelfLocation     AI's current world position
	 * @param ThreatLocation   Threat's world position
	 * @param OrbitRadius      Desired orbit distance
	 * @param Direction        +1 = clockwise, -1 = counter-clockwise
	 * @param AngleDeltaDeg    Degrees to advance this tick (OrbitSpeed * DeltaTime)
	 * @return New world position to MoveToLocation()
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tactical",
		meta = (DisplayName = "Compute Orbit Position"))
	static FVector ComputeOrbitPosition(
		const FVector& SelfLocation,
		const FVector& ThreatLocation,
		float OrbitRadius,
		float Direction,
		float AngleDeltaDeg);

	/**
	 * Compute the perpendicular (strafe) offset vector from threat direction.
	 * Simple left/right strafe without full orbit math.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tactical",
		meta = (DisplayName = "Compute Strafe Vector"))
	static FVector ComputeStrafeVector(
		const FVector& SelfLocation,
		const FVector& ThreatLocation,
		float Direction,
		float StrafeDistance);

	// ─────────────────────────────────────────────────────────────────────────
	//  TACTICAL PROBE CLUSTER (replaces EQS)
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Generate a ring of scored tactical probe points around a center position.
	 * Probes are projected onto NavMesh and scored for cover vs. attack use.
	 *
	 * @param WorldContext   Any UObject in the world
	 * @param CenterLocation Origin of the probe ring
	 * @param ThreatActor    The threat (used for LoS scoring)
	 * @param ProbeCount     How many points to test (8-16 recommended)
	 * @param ProbeRadius    Radius of the ring
	 * @param bScoreForCover True = high score for hidden spots; False = high LoS spots
	 * @param OutProbes      The resulting scored probes
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Tactical",
		meta = (WorldContext = "WorldContext", DisplayName = "Generate Tactical Probes"))
	static void GenerateTacticalProbes(
		const UObject* WorldContext,
		const FVector& CenterLocation,
		AActor* ThreatActor,
		int32 ProbeCount,
		float ProbeRadius,
		bool bScoreForCover,
		TArray<FNeuralTacticalProbe>& OutProbes);

	/**
	 * Return the best (highest scoring, nav-valid) probe from an array.
	 * Returns false if no valid probe found.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Tactical",
		meta = (DisplayName = "Get Best Tactical Probe"))
	static bool GetBestProbe(
		const TArray<FNeuralTacticalProbe>& Probes,
		FNeuralTacticalProbe& OutBest);

	// ─────────────────────────────────────────────────────────────────────────
	//  RETREAT / FLANK
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Find the best retreat point away from a threat (tests a back-arc of points).
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Tactical",
		meta = (WorldContext = "WorldContext", DisplayName = "Find Retreat Point"))
	static bool FindRetreatPoint(
		const UObject* WorldContext,
		const FVector& SelfLocation,
		const FVector& ThreatLocation,
		float RetreatDistance,
		int32 TestCount,
		FVector& OutRetreatLocation);

	/**
	 * Find a flanking position at 90° to the threat direction.
	 */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Tactical",
		meta = (WorldContext = "WorldContext", DisplayName = "Find Flank Point"))
	static bool FindFlankPoint(
		const UObject* WorldContext,
		const FVector& SelfLocation,
		const FVector& ThreatLocation,
		float FlankDistance,
		FVector& OutFlankLocation);

	// ─────────────────────────────────────────────────────────────────────────
	//  NAV UTILS
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Project a world point onto the nearest NavMesh.
	 * Returns false if no nav data found within Extent.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|NavUtils",
		meta = (WorldContext = "WorldContext", DisplayName = "Project Point To NavMesh"))
	static bool ProjectToNavMesh(
		const UObject* WorldContext,
		const FVector& WorldPoint,
		FVector& OutProjectedPoint,
		float Extent = 200.f);

	/**
	 * Get a random reachable point on the NavMesh within Radius of Origin.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|NavUtils",
		meta = (WorldContext = "WorldContext", DisplayName = "Random NavMesh Point In Radius"))
	static bool RandomNavMeshPointInRadius(
		const UObject* WorldContext,
		const FVector& Origin,
		float Radius,
		FVector& OutPoint);

	// ─────────────────────────────────────────────────────────────────────────
	//  LINE-OF-SIGHT
	// ─────────────────────────────────────────────────────────────────────────

	/**
	 * Simple LoS trace From → To. Returns true if unobstructed (clear LoS).
	 * Uses ECC_Visibility by default.
	 */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|NavUtils",
		meta = (WorldContext = "WorldContext", DisplayName = "Neural LoS Check"))
	static bool NeuralLoSCheck(
		const UObject* WorldContext,
		const FVector& From,
		const FVector& To,
		const AActor* IgnoreActor = nullptr);
};
