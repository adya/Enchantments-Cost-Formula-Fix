#pragma once

namespace ECFF::EnchantmentValueFix
{
	void Install();

	/// The game's cost function, which returns the cost of an enchantment with the given strength of effects made at the given Enchanting skill.
	float CalculateCost(float effectStrength, float skillLevel);

	/// Calculates the base cost of an enchantment that was made without this mod keeping track of it.
	///
	/// `cost` is the cost the game saved in the enchantment, and `skillLevel` is the Enchanting skill it is assumed to have been made at.
	/// The result is that cost scaled back up by how much cheaper the game makes enchantments at that skill compared to skill 0.
	float CalculateBaseCost(float cost, float skillLevel);
}
