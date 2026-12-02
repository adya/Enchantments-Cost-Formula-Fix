#pragma once

namespace ECFF::BaseCostStorage
{
	void Install();

	void Set(const RE::EnchantmentItem& enchantment, float baseCost);

	std::optional<float> Get(const RE::EnchantmentItem& enchantment);
}
