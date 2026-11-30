#include "LinkedEnchantmentsFix.h"
#include "Hooking.h"
#include "Patching.h"

namespace ECFF::LinkedEnchantmentsFix
{
	namespace
	{
		using EnchantConstructMenu = RE::CraftingSubMenus::EnchantConstructMenu;
		using CreateEffectFunctor = EnchantConstructMenu::CreateEffectFunctor;

		bool HasCost(const RE::EnchantmentItem* item, std::int32_t cost)
		{
			return item->data.flags.all(RE::EnchantmentItem::EnchantmentFlag::kCostOverride) && item->data.costOverride == cost;
		}

		bool HasSameEffects(const RE::EnchantmentItem* item, const RE::BSTArray<RE::Effect>& effects)
		{
			return std::ranges::equal(item->effects, effects, [](const RE::Effect* lhs, const RE::Effect& rhs) {
				return lhs &&
				       lhs->baseEffect == rhs.baseEffect &&
				       lhs->GetMagnitude() == rhs.GetMagnitude() &&
				       lhs->GetArea() == rhs.GetArea() &&
				       lhs->GetDuration() == rhs.GetDuration();
			});
		}

		/// When previewing temporary enchantment in the menu we want to detect 
		/// when the game tries to reuse previously created enchantment with a different cost.
		/// When this happens, we want to try and find an existing enchantment with that would have the new cost.
		/// When such enchantment is not found, we create a new one and add it to the list of created enchantments.
		struct PreviewCostPatch
		{
			// VR address library has no id for this function, so VR uses a raw offset (1.4.15).
			static inline constexpr REL::VariantID     relocation{ 50557, 51449, 0x89EB30 };
			static inline constexpr REL::VariantOffset offset{ 0x363, 0x333, 0x363 };

			// Reaches the conversion of the cost to an integer, because the thunk relies on it truncating.
			static inline constexpr Signature signature{
				"E8 ?? ?? ?? ?? F3 0F 11 86 14 02 00 00 48 8B BE E0 01 00 00 "
				"48 8B 07 48 8B CF FF 90 68 03 00 00 83 48 04 01 F3 48 0F 2C 9E 14 02 00 00"
			};

			static float calculate(float enchantingCost, float skillLevel, EnchantConstructMenu* menu)
			{
				const float cost = func(enchantingCost, skillLevel);

				auto&      functor = menu->createEffectFunctor;
				const auto current = functor.createdEnchantment;
				const auto manager = RE::BGSCreatedObjectManager::GetSingleton();
				if (!current || !manager) {
					return cost;
				}

				const bool isWeapon = functor.formType == RE::FormType::Weapon;
				const auto writtenCost = static_cast<std::int32_t>(cost);  // the game truncates the cost when writing it

				const RE::BSSpinLockGuard guard(manager->lock);

				const auto& entries = isWeapon ? manager->weaponEnchantments : manager->armorEnchantments;
				const auto  entry = std::ranges::find_if(entries, [&](const auto& data) { return data.magicItem == current; });

				// A single reference is the menu's own, so no item can be affected.
				if (entry == entries.end() || entry->refCount == 1 || HasCost(current, writtenCost)) {
					return cost;
				}

				RE::EnchantmentItem* replacement = nullptr;

				for (const auto& data : entries) {
					const auto item = static_cast<RE::EnchantmentItem*>(data.magicItem);
					if (item && HasCost(item, writtenCost) && HasSameEffects(item, functor.createdEffects) && manager->IncrementEnchantmentRef(item, isWeapon)) {
						replacement = item;
						break;
					}
				}

				if (!replacement) {
					replacement = isWeapon ? manager->AddNewWeaponEnchantment(functor.createdEffects) : manager->AddNewArmorEnchantment(functor.createdEffects);
					if (!replacement) {
						return cost;
					}
				}

				logger::debug("Enchantment {:08X} is in use with a different cost, using {:08X} for cost {}.", current->GetFormID(), replacement->GetFormID(), writtenCost);

				manager->DestroyEnchantment(current, isWeapon);  // releases the menu's reference to replaced enchantment
				functor.createdEnchantment = replacement;

				return cost;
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

			static void post_patch() { logger::info("\t\t🪝Installed PreviewCostPatch."); }
		};

		/// When we finally create the enchantment, we hook the standard function that would find and reuse one of existing enchantments,
		/// and make sure that instead we use whatever the preview ended up with.
		template <typename Call, bool isWeapon>
		struct CraftEnchantment_Base
		{
			static RE::EnchantmentItem* thunk(RE::BGSCreatedObjectManager* manager, RE::BSTArray<RE::Effect>& effects)
			{
				const auto& functor = stl::container_of(effects, &CreateEffectFunctor::createdEffects);

				if (functor.createdEnchantment && manager->IncrementEnchantmentRef(functor.createdEnchantment, isWeapon)) {
					return functor.createdEnchantment;
				}

				return Call::func(manager, effects);
			}
		};

		struct CraftWeaponEnchantmentHook
		{
			static inline constexpr REL::VariantID     relocation{ 50450, 51355, 0x897BD0 };
			static inline constexpr REL::VariantOffset offset{ 0xB3, 0xAE, 0xB3 };
			static inline constexpr Signature          signature{ "E8 ?? ?? ?? ?? EB 18 83 F8 04 75 16 48 8D 96 B8 01 00 00" };

			using Proxy = CraftEnchantment_Base<CraftWeaponEnchantmentHook, true>;

			static inline REL::Relocation<decltype(Proxy::thunk)> func;

			static void pre_hook() { logger::debug("Installing CraftWeaponEnchantmentHook hook..."); }

			static void post_hook() { logger::info("\t\t🪝Installed CraftWeaponEnchantmentHook hook."); }
		};

		struct CraftArmorEnchantmentHook
		{
			static inline constexpr REL::VariantID     relocation{ 50450, 51355, 0x897BD0 };
			static inline constexpr REL::VariantOffset offset{ 0xCD, 0xC8, 0xCD };

			static inline constexpr VariantSignature<"E8 ?? ?? ?? ?? 4C 8B E0 F3 48 0F 2C 86 18 02 00 00",
			                                         "E8 ?? ?? ?? ?? 4C 8B E0 F3 0F 2C 86 18 02 00 00",
			                                         "E8 ?? ?? ?? ?? 4C 8B E0 F3 48 0F 2C 86 18 02 00 00">
				signature;

			using Proxy = CraftEnchantment_Base<CraftArmorEnchantmentHook, false>;

			static inline REL::Relocation<decltype(Proxy::thunk)> func;

			static void pre_hook() { logger::debug("Installing CraftArmorEnchantmentHook hook..."); }

			static void post_hook() { logger::info("\t\t🪝Installed CraftArmorEnchantmentHook hook."); }
		};
	}

	void Install()
	{
		stl::install_patch<PreviewCostPatch>();
		stl::install_hook<CraftWeaponEnchantmentHook>();
		stl::install_hook<CraftArmorEnchantmentHook>();
	}
}
