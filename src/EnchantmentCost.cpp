#include "EnchantmentCost.h"
#include "BaseCostStorage.h"

namespace ECFF
{
	bool EnchantmentCost::Matches(const RE::EnchantmentItem& enchantment) const
	{
		return enchantment.data.flags.all(RE::EnchantmentItem::EnchantmentFlag::kCostOverride) &&
		       enchantment.data.costOverride == static_cast<std::int32_t>(cost) &&  // the game truncates the cost when writing it
		       BaseCostStorage::Get(enchantment) == baseCost;
	}

	void EnchantmentCost::Store(const RE::EnchantmentItem& enchantment) const
	{
		BaseCostStorage::Set(enchantment, baseCost);
	}
}
