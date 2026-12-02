#include "EnchantmentValueFix.h"
#include "BaseCostStorage.h"
#include "Hooking.h"
#include "Options.h"
#include "Patching.h"

namespace ECFF::EnchantmentValueFix
{
	namespace
	{
		float CalculateCost(float effectStrength, float skillLevel)
		{
			static const REL::Relocation<float(float, float)> func{ REL::VariantID{ 25911, 26494, 0x3D06C0 } };
			return func(effectStrength, skillLevel);
		}

		float CalculateSkillEfficiency(float skillLevel)
		{
			const auto costAtZero = CalculateCost(1.0f, 0.0f);
			if (costAtZero <= 0.0f) {
				return 1.0f;
			}

			const auto costAtSkill = std::max(CalculateCost(1.0f, std::max(skillLevel, 0.0f)), 0.0001f);
			return costAtZero / costAtSkill;
		}

		float CalculateValueMult(float efficiency)
		{
			const auto ceiling = CalculateEfficiencyCeiling();
			if (ceiling <= 1.01f) {
				return 1.0f;
			}

			const auto multiplier = std::clamp(Options::ValueMultiplier(), 1.0f, ceiling - 0.01f);
			const auto strength = std::log(multiplier) / std::log(ceiling);

			efficiency = std::max(efficiency, 1.0f);
			if (efficiency <= ceiling) {
				return std::pow(efficiency, strength);
			}

			// Past it the bonus flattens out towards the ceiling, leaving the curve smoothly: it has the same slope where they meet. NLA taught me this :P
			const auto steepness = strength * multiplier / (ceiling - multiplier);
			return ceiling - (ceiling - multiplier) * std::pow(ceiling / efficiency, steepness);
		}

		std::optional<float> CalculateValueCost(const RE::EnchantmentItem& enchantment, float savedCost)
		{
			if (!enchantment.data.flags.all(RE::EnchantmentItem::EnchantmentFlag::kCostOverride)) {
				return std::nullopt;
			}

			const auto baseCost = BaseCostStorage::Get(enchantment);
			if (!baseCost) {
				return std::nullopt;
			}

			return *baseCost * CalculateValueMult(*baseCost / std::max(savedCost, 1.0f));
		}

		struct WeaponValuePatch
		{
			static inline constexpr REL::VariantID     relocation{ 15757, 15995, 0x1E7280 };
			static inline constexpr REL::VariantOffset offset{ 0x14A, 0x149, 0x14A };
			static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? F3 0F 2C C0 EB 02 8B C3" };

			static float calculate(float value, float maxCharge, float cost, const RE::EnchantmentItem* enchantment)
			{
				return func(value, maxCharge, CalculateValueCost(*enchantment, cost).value_or(cost));
			}

			static inline REL::Relocation<float(float, float, float)> func;

			static void patch(std::uintptr_t address)
			{
				// The enchantment is in rsi here, pass it as the fourth argument.
				struct Stub : Xbyak::CodeGenerator
				{
					Stub()
					{
						mov(r9, rsi);
						mov(rax, reinterpret_cast<std::uintptr_t>(&calculate));
						jmp(rax);
					}
				} stub;

				auto& trampoline = SKSE::GetTrampoline();
				func = trampoline.write_call<5>(address, trampoline.allocate(stub));
			}

			static void pre_patch() { logger::debug("Installing WeaponValuePatch..."); }

			static void post_patch() { logger::info("\t\t🪝Installed WeaponValuePatch."); }
		};

		struct ArmorValueHook
		{
			static inline constexpr REL::VariantID     relocation{ 15757, 15995, 0x1E7280 };
			static inline constexpr REL::VariantOffset offset{ 0xEE, 0xED, 0xEE };
			static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? F3 0F 2C C8 66 0F 6E C9 0F 5B C9 F3 0F 5C C1 0F 2F 05" };

			static float thunk(const RE::EnchantmentItem* enchantment, RE::Actor* caster)
			{
				const auto cost = func(enchantment, caster);
				return CalculateValueCost(*enchantment, cost).value_or(cost);
			}

			static inline REL::Relocation<decltype(thunk)> func;

			static void pre_hook() { logger::debug("Installing ArmorValueHook hook..."); }

			static void post_hook() { logger::info("\t\t🪝Installed ArmorValueHook hook."); }
		};
	}

	EnchantmentCost CalculateCosts(float effectStrength, float skillLevel, const std::function<float(float, float)>& getCost)
	{
		return { getCost(effectStrength, skillLevel), getCost(effectStrength, 0.0f) };
	}

	float CalculateEfficiencyCeiling()
	{
		return CalculateSkillEfficiency(100);
	}

	void Install()
	{
		stl::install_patch<WeaponValuePatch>();
		stl::install_hook<ArmorValueHook>();
	}
}
