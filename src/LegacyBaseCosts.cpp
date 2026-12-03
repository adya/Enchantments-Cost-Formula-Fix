#include "LegacyBaseCosts.h"
#include "BaseCostStorage.h"
#include "EnchantmentValueFix.h"

#include <functional>

namespace ECFF::LegacyBaseCosts
{
	namespace
	{
		/// The cost of an enchantment with the effect strength 1 made at the given skill, according to the formula of mod version 2.0.
		std::optional<float> CalculateVersion2Cost(float skillLevel)
		{
			const auto settings = RE::GameSettingCollection::GetSingleton();
			if (!settings) {
				return std::nullopt;
			}

			const auto get = [&](const char* name) -> std::optional<float> {
				const auto setting = settings->GetSetting(name);
				return setting ? std::optional{ setting->GetFloat() } : std::nullopt;
			};

			const auto mult = get("fEnchantingSkillCostMult");
			const auto base = get("fEnchantingSkillCostBase");
			const auto scale = get("fEnchantingSkillCostScale");
			if (!mult || !base || !scale) {
				return std::nullopt;
			}

			return *mult * (1.5f - std::exp(-std::pow(skillLevel * *base, *scale)));
		}

		/// The cost of an enchantment with the effect strength 1 made at the given skill, according to the "Reversed" option of mod version 1.x.
		///
		/// Its script replaced fEnchantingSkillCostMult with `mult^0.75 * (1 + factor) / (1 - factor)`, where
		/// `factor = sqrt(skill * 0.001)`, and the game's formula multiplied that by `1 - factor`.
		std::optional<float> CalculateReversedCost(float skillLevel)
		{
			const auto settings = RE::GameSettingCollection::GetSingleton();
			const auto mult = settings ? settings->GetSetting("fEnchantingSkillCostMult") : nullptr;
			if (!mult) {
				return std::nullopt;
			}

			return std::pow(mult->GetFloat(), 0.75f) * (1.0f + std::sqrt(skillLevel * 0.001f));
		}

		/// How much the cost made with `formula` has to be scaled to become the one the game would calculate at the given skill.
		std::optional<float> CalculateCostCorrection(Formula formula, float skillLevel)
		{
			std::optional<float> oldCost;

			switch (formula) {
			case Formula::kFixed:
				// Without the skill factor every skill costs as much as skill 0.
				oldCost = EnchantmentValueFix::CalculateCost(1.0f, 0.0f);
				break;
			case Formula::kReversed:
				oldCost = CalculateReversedCost(skillLevel);
				break;
			case Formula::kVersion2:
				oldCost = CalculateVersion2Cost(skillLevel);
				break;
			default:
				return 1.0f;
			}

			if (!oldCost || *oldCost <= 0.0f) {
				return std::nullopt;
			}

			return EnchantmentValueFix::CalculateCost(1.0f, skillLevel) / *oldCost;
		}

		void ForEachEnchantment(const std::function<void(RE::EnchantmentItem&)>& action)
		{
			const auto manager = RE::BGSCreatedObjectManager::GetSingleton();
			if (!manager) {
				return;
			}

			const RE::BSSpinLockGuard guard(manager->lock);

			for (const auto* enchantments : { &manager->weaponEnchantments, &manager->armorEnchantments }) {
				for (const auto& data : *enchantments) {
					if (const auto enchantment = static_cast<RE::EnchantmentItem*>(data.magicItem)) {
						action(*enchantment);
					}
				}
			}
		}

		/// Whether the enchantment has a saved cost and no base cost yet. The ones with the cost calculated by the game are left alone.
		bool IsWithoutBaseCost(const RE::EnchantmentItem& enchantment)
		{
			return enchantment.data.flags.all(RE::EnchantmentItem::EnchantmentFlag::kCostOverride) && enchantment.data.costOverride > 0 &&
			       !BaseCostStorage::Get(enchantment);
		}
	}

	bool IsOldPluginLoaded()
	{
		const auto data = RE::TESDataHandler::GetSingleton();
		return data && (data->LookupLoadedModByName(kOldPluginName) || data->LookupLoadedLightModByName(kOldPluginName));
	}

	bool HasEnchantmentsWithoutBaseCost()
	{
		const auto manager = RE::BGSCreatedObjectManager::GetSingleton();
		if (!manager) {
			return false;
		}

		const RE::BSSpinLockGuard guard(manager->lock);

		const auto isWithoutBaseCost = [](const auto& data) {
			const auto enchantment = static_cast<const RE::EnchantmentItem*>(data.magicItem);
			return enchantment && IsWithoutBaseCost(*enchantment);
		};

		return std::ranges::any_of(manager->weaponEnchantments, isWithoutBaseCost) ||
		       std::ranges::any_of(manager->armorEnchantments, isWithoutBaseCost);
	}

	std::size_t Recalculate(float skillLevel, Formula formula)
	{
		const auto correction = CalculateCostCorrection(formula, skillLevel);
		if (!correction) {
			logger::error("Failed to calculate the cost of old enchantments, nothing was recalculated.");
			return 0;
		}

		std::size_t recalculated = 0;

		ForEachEnchantment([&](RE::EnchantmentItem& enchantment) {
			if (!IsWithoutBaseCost(enchantment)) {
				return;
			}

			const auto savedCost = enchantment.data.costOverride;
			auto       cost = static_cast<float>(savedCost);

			if (formula != Formula::kVanilla) {
				cost = std::max(cost * *correction, 1.0f);
				enchantment.data.costOverride = static_cast<std::int32_t>(cost);
			}

			const auto baseCost = EnchantmentValueFix::CalculateBaseCost(cost, skillLevel);
			BaseCostStorage::Set(enchantment, baseCost);
			++recalculated;

			logger::info("Enchantment {:08X}: cost {} -> {}, base cost {:.1f}.", enchantment.GetFormID(), savedCost, enchantment.data.costOverride, baseCost);
		});

		logger::info("Recalculated {} enchantments, assuming the skill {:.0f} and the formula {}.", recalculated, skillLevel, static_cast<int>(formula));
		return recalculated;
	}
}
