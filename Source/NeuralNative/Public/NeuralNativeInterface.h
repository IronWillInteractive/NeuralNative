// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeInterface.h
// Implement this interface on any Character or Pawn to integrate with NeuralNative.
// The BrainComponent queries this interface for health and other game-specific data
// without creating hard dependencies on your project's character class.
//
// USAGE:
//   class AMyCharacter : public ACharacter, public INeuralNativeInterface { ... }

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "NeuralNativeInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UNeuralNativeInterface : public UInterface
{
	GENERATED_BODY()
};

class NEURALNATIVE_API INeuralNativeInterface
{
	GENERATED_BODY()

public:
	// ── Health Queries ───────────────────────────────────────────────────────
	/** Return current health (0 to MaxHealth) */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	float GetCurrentHealth() const;

	/** Return maximum health */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	float GetMaxHealth() const;

	/** Return health as 0-1 fraction */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	float GetHealthPercent() const;

	// ── Movement Query ───────────────────────────────────────────────────────
	/** Return current movement speed */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	float GetCurrentSpeed() const;

	// ── Team Query ───────────────────────────────────────────────────────────
	/** Return team ID (for affiliation checks) */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	int32 GetNeuralTeamID() const;

	// ── Event Callbacks (optional) ───────────────────────────────────────────
	/** Called when the AI's neural state changes */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	void OnNeuralStateChanged(ENeuralState OldState, ENeuralState NewState);

	/** Called when the AI acquires a new primary target */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	void OnNeuralTargetAcquired(AActor* NewTarget);

	/** Called when the AI loses its primary target */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NeuralNative|Interface")
	void OnNeuralTargetLost(AActor* LostTarget);
};

// Pull in ENeuralState for the interface method signatures
#include "NeuralNativeTypes.h"
