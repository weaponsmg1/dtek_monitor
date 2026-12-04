#pragma once

#include "string"
#include "map"

class Translator
{
private:
	std::string currentLang;
	std::map<std::string, std::string> ukDict;
	std::map<std::string, std::string> enDict;

	void initDictionaries();

public:
	Translator();
	void setLanguage(const std::string& lang);
	std::string getLanguage() const;
	const char* get(const std::string& key) const;
	std::string format(const std::string& key, const std::map<std::string, std::string>& vars) const;
	std::string formatDuration(int minutes) const;
	std::string getSlotStateLabel(const std::string& slotState) const;
};
