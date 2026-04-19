// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible
//
// NeuralNativeAIController.h
// The custom AIController powering all NeuralNative NPCs.
// Auto-spawned by the BrainComponent if the pawn has none.
// Handles: Team affiliation, perception routing, movement requests.
//
// You do NOT need to manually assign this controller to your NPC Blueprints —
// the BrainComponent will auto-spawn it on BeginPlay if missing.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Damage.h"
#include "GenericTeamAgentInterface.h"
#include "NeuralNativeTypes.h"
#include "NeuralNativeAIController.generated.h"

class UNeuralNativeBrainComponent;
class UNeuralNativeConfig;

// ─────────────────────────────────────────────────────────────────────────────
//  ANeuralNativeAIController
// ─────────────────────────────────────────────────────────────────────────────
UCLASS(ClassGroup = "NeuralNative", meta = (DisplayName = "NeuralNative AI Controller"))
class NEURALNATIVE_API ANeuralNativeAIController : public AAIController
{
	GENERATED_BODY()

public:
	ANeuralNativeAIController(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// ── Overrides ─────────────────────────────────────────────────────────────
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void Tick(float DeltaTime) override;

	// ── Team Interface ────────────────────────────────────────────────────────
	virtual void SetGenericTeamId(const FGenericTeamId& TeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;

	// ── Perception ────────────────────────────────────────────────────────────
	/** Configure perception senses from a config asset. Called by BrainComponent. */
	void ConfigurePerception(const UNeuralNativeConfig* Config);

	/** Returns the AI Perception Component owned by this controller */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Perception")
	UAIPerceptionComponent* GetNeuralPerception() const { return NeuralPerceptionComp; }

	// ── Movement Helpers ──────────────────────────────────────────────────────
	/** Safe MoveToLocation. Returns false if NavMesh unavailable */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Movement")
	bool NeuralMoveTo(const FVector& Destination, float AcceptanceRadius = 60.f);

	/** Stop current movement and clear move target */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Movement")
	void NeuralStopMovement();

	/** Focus eyes (and aim) on a target actor */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Movement")
	void NeuralSetFocus(AActor* FocusTarget);

	/** Clear focus */
	UFUNCTION(BlueprintCallable, Category = "NeuralNative|Movement")
	void NeuralClearFocus();

	// ── Brain Access ──────────────────────────────────────────────────────────
	/** Returns the BrainComponent on the possessed pawn (if any) */
	UFUNCTION(BlueprintPure, Category = "NeuralNative|Brain")
	UNeuralNativeBrainComponent* GetBrainComponent() const;

	// ── Perception Delegate ───────────────────────────────────────────────────
	UFUNCTION()
	void HandlePerceptionUpdate(AActor* Actor, FAIStimulus Stimulus);

protected:
	/** Baked-in AI Perception Component — no editor setup needed */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NeuralNative|Perception")
	TObjectPtr<UAIPerceptionComponent> NeuralPerceptionComp;

	/** Sight config instance — configured from UNeuralNativeConfig at runtime */
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	/** Hearing config instance */
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	/** Damage sense config instance */
	UPROPERTY()
	TObjectPtr<UAISenseConfig_Damage> DamageConfig;

private:
	FGenericTeamId TeamId;
};
