// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk

#include "NeuralNativeInterface.h"

// Default implementations — override in your Character class.
// These are the fallbacks if the implementor does not provide their own.

float INeuralNativeInterface::GetCurrentHealth_Implementation() const   { return 100.f; }
float INeuralNativeInterface::GetMaxHealth_Implementation() const        { return 100.f; }
float INeuralNativeInterface::GetHealthPercent_Implementation() const    { return 1.f;   }
float INeuralNativeInterface::GetCurrentSpeed_Implementation() const     { return 0.f;   }
int32 INeuralNativeInterface::GetNeuralTeamID_Implementation() const     { return 255;   }

void INeuralNativeInterface::OnNeuralStateChanged_Implementation(ENeuralState OldState, ENeuralState NewState) {}
void INeuralNativeInterface::OnNeuralTargetAcquired_Implementation(AActor* NewTarget) {}
void INeuralNativeInterface::OnNeuralTargetLost_Implementation(AActor* LostTarget) {}
