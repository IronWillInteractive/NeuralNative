// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk
// UE5.5 - 5.7 Compatible

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FNeuralNativeModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
