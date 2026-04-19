// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeTypes.h
// Core enums and structs for the NeuralNative AI framework.
// Direct memory replaces Blackboard. Zero asset dependencies.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NeuralNativeTypes.generated.h"

// ─────────────────────────────────────────────────────────────────────────────
//  NEURAL STATE — The finite state machine heart of every NeuralNative NPC.
//  Extend or subclass; use as-is for standard combat/patrol/stealth games.
// ─────────────────────────────────────────────────────────────────────────────
UENUM(BlueprintType)
enum class ENeuralState : uint8
{
	Idle          UMETA(DisplayName = "Idle"),
	Patrolling    UMETA(DisplayName = "Patrolling"),
	Investigating UMETA(DisplayName = "Investigating"),
	Alerted       UMETA(DisplayName = "Alerted"),
	Engaging      UMETA(DisplayName = "Engaging"),
	Strafing      UMETA(DisplayName = "Strafing"),
	Suppressed    UMETA(DisplayName = "Suppressed"),
	Retreating    UMETA(DisplayName = "Retreating"),
	Searching     UMETA(DisplayName = "Searching"),
	Dead          UMETA(DisplayName = "Dead"),
	Custom        UMETA(DisplayName = "Custom (Override in Subclass)"),
};

// ─────────────────────────────────────────────────────────────────────────────
//  SENSE RESULT — What perception reported this frame.
// ─────────────────────────────────────────────────────────────────────────────
UENUM(BlueprintType)
enum class ENeuralSenseResult : uint8
{
	None         UMETA(DisplayName = "None"),
	SightGained  UMETA(DisplayName = "Sight Gained"),
	SightLost    UMETA(DisplayName = "Sight Lost"),
	HeardNoise   UMETA(DisplayName = "Heard Noise"),
	Touched      UMETA(DisplayName = "Touched / Damaged"),
};

// ─────────────────────────────────────────────────────────────────────────────
//  TACTICAL PROBE RESULT — Single candidate point scored for tactical movement
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralTacticalProbe
{
	GENERATED_BODY()

	/** World position of this probe */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Tactical")
	FVector WorldLocation = FVector::ZeroVector;

	/** Composite score (higher = better for current goal) */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Tactical")
	float Score = 0.f;

	/** True if a NavMesh point was successfully projected here */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Tactical")
	bool bNavValid = false;

	/** True if this point has line-of-sight to threat */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Tactical")
	bool bHasLoS = false;
};

// ─────────────────────────────────────────────────────────────────────────────
//  MEMORY RECORD — What the AI remembers about a perceived actor.
//  Mirrors the SenseSystem concept of a "SenseRecord" but as pure C++ struct.
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralMemoryRecord
{
	GENERATED_BODY()

	/** The actor we have a memory of */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	TWeakObjectPtr<AActor> Actor;

	/** Last known world position */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	FVector LastKnownLocation = FVector::ZeroVector;

	/** World time when last confirmed (seen / heard) */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	float LastConfirmedTime = -1.f;

	/** World time memory expires (0 = never) */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	float ExpiryTime = 0.f;

	/** Is the target currently in line-of-sight? */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	bool bCurrentlyVisible = false;

	/** Threat level 0-1 used to prioritize targets */
	UPROPERTY(BlueprintReadOnly, Category = "NeuralNative|Memory")
	float ThreatScore = 0.f;

	bool IsValid() const { return Actor.IsValid(); }
	bool IsExpired(float CurrentTime) const
	{
		return (ExpiryTime > 0.f) && (CurrentTime > ExpiryTime);
	}
};

// ─────────────────────────────────────────────────────────────────────────────
//  PATROL POINT
// ─────────────────────────────────────────────────────────────────────────────
USTRUCT(BlueprintType)
struct NEURALNATIVE_API FNeuralPatrolPoint
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol")
	FVector Location = FVector::ZeroVector;

	/** How long to wait at this point (seconds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol")
	float WaitTime = 1.5f;

	/** Tag-gated: only visit this point if the AI has this tag (leave empty = always) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NeuralNative|Patrol")
	FGameplayTag RequiredTag;
};
