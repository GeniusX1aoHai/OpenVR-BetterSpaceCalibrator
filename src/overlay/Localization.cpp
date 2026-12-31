#include "stdafx.h"
#include "Localization.h"

#include <string>

namespace
{
	constexpr const char* kRegistryKey = "Software\\SpaceCalibrator-AutoChaperone";
	constexpr const char* kLanguageValue = "UiLanguage";

	UiLanguage g_language = UiLanguage::System;
	bool g_chinese = false;
	bool g_initialised = false;

	std::string ReadLanguagePreference()
	{
		DWORD size = 0;
		auto result = RegGetValueA(HKEY_CURRENT_USER, kRegistryKey, kLanguageValue,
			RRF_RT_REG_SZ, nullptr, nullptr, &size);
		if (result != ERROR_SUCCESS || size < 2)
			return {};

		std::string value(size, '\0');
		result = RegGetValueA(HKEY_CURRENT_USER, kRegistryKey, kLanguageValue,
			RRF_RT_REG_SZ, nullptr, &value[0], &size);
		if (result != ERROR_SUCCESS)
			return {};

		value.resize(strnlen_s(value.c_str(), value.size()));
		return value;
	}

	void WriteLanguagePreference(UiLanguage language)
	{
		const char* value = "system";
		if (language == UiLanguage::English)
			value = "en-US";
		else if (language == UiLanguage::SimplifiedChinese)
			value = "zh-CN";

		HKEY key = nullptr;
		if (RegCreateKeyExA(HKEY_CURRENT_USER, kRegistryKey, 0, nullptr, 0,
			KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
			return;

		const DWORD size = static_cast<DWORD>(strlen(value) + 1);
		RegSetValueExA(key, kLanguageValue, 0, REG_SZ,
			reinterpret_cast<const BYTE*>(value), size);
		RegCloseKey(key);
	}

	bool ResolveSystemChinese()
	{
		const LANGID languageId = GetUserDefaultUILanguage();
		// Both Simplified and Traditional Chinese systems start in Simplified
		// Chinese; English can be selected at any time in the settings.
		return PRIMARYLANGID(languageId) == LANG_CHINESE;
	}

	void Resolve()
	{
		if (g_language == UiLanguage::System)
			g_chinese = ResolveSystemChinese();
		else
			g_chinese = g_language == UiLanguage::SimplifiedChinese;
	}
}

namespace Loc
{
	void Init()
	{
		if (g_initialised)
			return;

		const auto preference = ReadLanguagePreference();
		if (preference == "en-US")
			g_language = UiLanguage::English;
		else if (preference == "zh-CN")
			g_language = UiLanguage::SimplifiedChinese;
		else
			g_language = UiLanguage::System;

		Resolve();
		g_initialised = true;
	}

	UiLanguage GetLanguage()
	{
		if (!g_initialised)
			Init();
		return g_language;
	}

	void SetLanguage(UiLanguage language)
	{
		if (!g_initialised)
			Init();

		g_language = language;
		Resolve();
		WriteLanguagePreference(language);
	}

	bool IsChinese()
	{
		if (!g_initialised)
			Init();
		return g_chinese;
	}
}
