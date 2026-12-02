#pragma once

#include "EnchantmentCost.h"

namespace ECFF::EnchantmentValueFix
{
	void Install();

	/// Calculates the cost of an enchantment made at the given Enchanting skillLevel.
	///
	/// `getCost` is the game's cost function, which returns the cost for the strength of the effects and the skill.
	EnchantmentCost CalculateCosts(float effectStrength, float skillLevel, const std::function<float(float, float)>& getCost);

	/// The efficiency of skill 100. 
	///
	/// The gold value of an enchantment never grows faster than its uses, so the value multiplier can't be that high.
	float CalculateEfficiencyCeiling();
}
