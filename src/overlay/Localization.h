#pragma once

// User interface language preference. System is resolved from the Windows UI
// language on first launch (or whenever this option is selected).
enum class UiLanguage
{
	System,
	English,
	SimplifiedChinese,
};

namespace Loc
{
	void Init();
	UiLanguage GetLanguage();
	void SetLanguage(UiLanguage language);
	bool IsChinese();

	// Returns the Simplified Chinese text when the active language is Chinese,
	// otherwise the English text. Both arguments are static literals.
	inline const char* Tr(const char* english, const char* chinese)
	{
		return IsChinese() ? chinese : english;
	}
}

inline const char* L(const char* english, const char* chinese)
{
	return Loc::Tr(english, chinese);
}
