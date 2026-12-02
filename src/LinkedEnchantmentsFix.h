#pragma once

#include "EnchantmentCost.h"

namespace ECFF::LinkedEnchantmentsFix
{
	void Install();

	/// Ensures that the echantment currently being previewed in the menu matches calculated costs.
	///
	/// The game reuses an existing created enchantment with the same effects regardless of the cost.
	/// This makes it overwrite the cost of the existing enchantment with new values.
	///
	/// To avoid this, we make sure that menu uses an enchantment that is either identical in both effects and cost, or that is created with the given cost.
	RE::EnchantmentItem* UseMatchingEnchantment(RE::CraftingSubMenus::EnchantConstructMenu& menu, bool isWeapon, const EnchantmentCost& cost);
}
