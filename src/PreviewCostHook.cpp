#include "PreviewCostHook.h"
#include "EnchantmentValueFix.h"
#include "Hooking.h"
#include "LinkedEnchantmentsFix.h"
#include "Patching.h"

namespace ECFF::PreviewCostHook
{
	namespace
	{
		using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;

		/// Replaces the call of the cost function in the preview, so that the menu is known.
		/// 
		/// Here we calculate the cost per hit for current skill as well as baseline at skill 0.
		/// This cost is then passed to LinkedEnchantmentsFix, to figure out whether we need to create a new enchantment or can use an existing one.
		struct PreviewCostPatch
		{
			static inline constexpr REL::VariantID     relocation{ 50557, 51449, 0x89EB30 };
			static inline constexpr REL::VariantOffset offset{ 0x363, 0x333, 0x363 };

			static inline constexpr Signature signature{
				"E8 ?? ?? ?? ?? F3 0F 11 86 14 02 00 00 48 8B BE E0 01 00 00 "
				"48 8B 07 48 8B CF FF 90 68 03 00 00 83 48 04 01 F3 48 0F 2C 9E 14 02 00 00"
			};

			static float calculate(float effectStrength, float skillLevel, EnchantConstructMenu* menu)
			{
				const bool isWeapon = menu->createEffectFunctor.formType == RE::FormType::Weapon;

				const auto cost = EnchantmentValueFix::CalculateCosts(effectStrength, skillLevel, func);

				const auto enchantment = LinkedEnchantmentsFix::UseMatchingEnchantment(*menu, isWeapon, cost);
				if (enchantment) {
					cost.Store(*enchantment);
				}

				return cost.cost;
			}

			static inline REL::Relocation<float(float, float)> func;

			static void patch(std::uintptr_t address)
			{
				// The menu is in rsi here, pass it as the third argument.
				struct Stub : Xbyak::CodeGenerator
				{
					Stub()
					{
						mov(r8, rsi);
						mov(rax, reinterpret_cast<std::uintptr_t>(&calculate));
						jmp(rax);
					}
				} stub;

				auto& trampoline = SKSE::GetTrampoline();
				func = trampoline.write_call<5>(address, trampoline.allocate(stub));
			}

			static void pre_patch() { logger::debug("Installing PreviewCostPatch..."); }

			static void post_patch() { logger::info("\t\t🪝Installed PreviewCostPatch."); }
		};
	}

	void Install()
	{
		stl::install_patch<PreviewCostPatch>();
	}
}
