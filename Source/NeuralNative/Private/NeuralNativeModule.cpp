// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk

#include "NeuralNativeModule.h"
#include "NeuralNativeTags.h"

#define LOCTEXT_NAMESPACE "FNeuralNativeModule"

void FNeuralNativeModule::StartupModule()
{
	// Native tags are auto-registered via UE_DEFINE_GAMEPLAY_TAG in the .cpp
	UE_LOG(LogTemp, Log, TEXT("[NeuralNative] Plugin loaded. v1.0.0 | Iron Will Interactive"));
}

void FNeuralNativeModule::ShutdownModule()
{
	UE_LOG(LogTemp, Log, TEXT("[NeuralNative] Plugin unloaded."));
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FNeuralNativeModule, NeuralNative)
