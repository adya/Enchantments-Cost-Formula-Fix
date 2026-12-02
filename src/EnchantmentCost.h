#pragma once

namespace ECFF
{
	struct EnchantmentCost
	{
		/// The original cost that is written into the enchantment.
		///
		/// This one is used to calculate how much a single hit costs.
		float cost;

		/// The cost of an enchantment wit the same strength, but calculated as skill 0.
		///
		/// This one is used to calculate how much skill improves the enchantment.
		/// Based on this, we calculate the value multiplier.
		float baseCost;

		/// Checks whether given enchantment is using the same costs.
		bool Matches(const RE::EnchantmentItem& enchantment) const;

		/// Stores the base cost for the enchantment.
		void Store(const RE::EnchantmentItem& enchantment) const;
	};
}
