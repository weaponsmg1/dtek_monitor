#pragma once

#include "Models.h"
#include "string"

class SettingsManager
{
private:
	std::wstring exeDir;
	std::wstring exePath;
	std::wstring appDataDir;
	std::wstring activeConfigPath;

	bool readFileUtf8(const std::wstring& path, std::string& outText) const;
	bool writeFileUtf8(const std::wstring& path, const std::string& text) const;
	void ensureDir(const std::wstring& dirPath) const;

public:
	SettingsManager();

	bool loadSettings(AppSettings& outSettings);
	bool saveSettings(const AppSettings& settings);
	std::string getConfigPathUtf8() const;
	std::wstring getWebViewUserDataDir() const;

	bool loadDirectoryCache(const std::string& regionId, AddressDirectory& outDir) const;
	void saveDirectoryCache(const AddressDirectory& dir) const;

	bool loadScheduleCache(const AddressProfile& profile, std::string& outRawJson) const;
	void saveScheduleCache(const AddressProfile& profile, const std::string& rawJson) const;

	bool getWindowsAutoStart() const;
	void setWindowsAutoStart(bool enabled) const;
};
