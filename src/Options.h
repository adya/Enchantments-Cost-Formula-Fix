#pragma once

namespace ECFF::Options
{
	inline constexpr float kMinValueMultiplier = 1.0f;
	inline constexpr float kMaxValueMultiplier = 4.0f;
	inline constexpr float kDefaultValueMultiplier = 1.85f;

	void Load();
	void Save();

	float ValueMultiplier();
	void  SetValueMultiplier(float multiplier);
}
