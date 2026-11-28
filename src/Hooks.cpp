#include "Hooks.h"
#include "Hooking.h"
#include "Options.h"

namespace ECFF
{
	// Replaces the whole function that calculates enchantment cost.
	struct CalculateCostHook
	{
		// VR address library has no id for this function, so VR uses a raw offset (1.4.15).
		static inline constexpr REL::VariantID relocation{ 25911, 26494, 0x3D06C0 };

		// Covers the whole function, since all of it gets replaced. Identical in SE, AE and VR.
		static inline constexpr Signature signature{
			"48 83 EC 48 0F 29 74 24 30 0F 29 7C 24 20 0F 28 F8 "
			"F3 0F 10 05 ?? ?? ?? ?? F3 0F 59 C1 F3 0F 10 0D ?? ?? ?? ?? E8 ?? ?? ?? ?? "
			"F3 0F 10 35 ?? ?? ?? ?? F3 0F 10 0D ?? ?? ?? ?? F3 0F 5C F0 0F 28 C7 E8 ?? ?? ?? ?? "
			"F3 0F 59 05 ?? ?? ?? ?? 0F 28 7C 24 20 F3 0F 59 F0 0F 28 C6 0F 28 74 24 30 48 83 C4 48 C3"
		};

		static float thunk(float enchantingCost, float skillLevel)
		{
			using namespace ECFF::Settings;
			return fEnchantingSkillCostMult() * std::pow(enchantingCost, fEnchantingCostExponent()) * (1.5 - std::exp(-std::pow(skillLevel * fEnchantingSkillCostBase(), fEnchantingSkillCostScale())));
		}

		static void pre_hook() { logger::debug("Installing CalculateCostHook hook..."); }

		static void post_hook() { logger::info("\t\t🪝Installed CalculateCostHook hook."); }
	};

	void Install()
	{
		stl::install_hook<CalculateCostHook>();
	}
}
