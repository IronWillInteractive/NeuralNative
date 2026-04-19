// NeuralNative Plugin
// Iron Will Interactive | Author: Asterisk

#include "NeuralNativeConfig.h"
#include "NeuralNativeTags.h"

UNeuralNativeConfig::UNeuralNativeConfig()
{
	// Default archetype: generic melee brawler
	ArchetypeTags.AddTag(NeuralTag_Archetype_Brawler);
	TeamTag = NeuralTag_Team_Hostile;

	// Default target filter already set inline in FNeuralTargetFilter default constructor:
	//   ActorTagFilters = { { "PlayerCharacter", true, 1.0f } }
}
