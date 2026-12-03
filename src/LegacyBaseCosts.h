#pragma once

namespace ECFF::LegacyBaseCosts
{
	enum class Formula
	{
		kVanilla,
		kFixed,
		kReversed,
		kVersion2,
	};

	inline constexpr const char* kOldPluginName = "Enchantments Cost Formula Fix.esp";

	bool IsOldPluginLoaded();

	bool HasEnchantmentsWithoutBaseCost();

	/// Gives a base cost to the enchantments that don't have one, as if they were made at `skillLevel`.
	///
	/// Returns how many enchantments got a base cost.
	std::size_t Recalculate(float skillLevel, Formula formula);
}
