#include "Options.h"

#include <SimpleIni.h>
#include <atomic>

namespace ECFF::Options
{
	namespace
	{
		constexpr auto kPath = R"(Data\SKSE\Plugins\EnchantingCostFormulaFix.ini)";
		constexpr auto kValueMultiplierKey = "fValueMultiplier";

		std::atomic<float> valueMultiplier{ kDefaultValueMultiplier };
	}

	void Load()
	{
		valueMultiplier = kDefaultValueMultiplier;

		CSimpleIniA ini;
		if (ini.LoadFile(kPath) < 0) {
			logger::info("No settings file found, using defaults.");
			return;
		}

		SetValueMultiplier(static_cast<float>(ini.GetDoubleValue("", kValueMultiplierKey, kDefaultValueMultiplier)));

		logger::info("Loaded settings: value multiplier {:.2f}.", ValueMultiplier());
	}

	void Save()
	{
		CSimpleIniA ini;
		ini.LoadFile(kPath);
		ini.SetDoubleValue("", kValueMultiplierKey, ValueMultiplier(), nullptr);

		if (ini.SaveFile(kPath) < 0) {
			logger::error("Failed to save settings to {}.", kPath);
		}
	}

	float ValueMultiplier()
	{
		return valueMultiplier;
	}

	void SetValueMultiplier(float multiplier)
	{
		valueMultiplier = std::isfinite(multiplier) ? std::clamp(multiplier, kMinValueMultiplier, kMaxValueMultiplier) : kDefaultValueMultiplier;
	}
}
