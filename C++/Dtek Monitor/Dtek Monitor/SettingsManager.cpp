#include "SettingsManager.h"
#include "windows.h"
#include "shlobj.h"
#include "fstream"
#include "sstream"
#include "ctime"
#include "vendor/json/json.hpp"

using Json = nlohmann::json;

SettingsManager::SettingsManager()
{
	wchar_t buf[MAX_PATH] = {};
	DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
	exePath = std::wstring(buf, len);
	size_t slash = exePath.find_last_of(L"\\/");
	exeDir = (slash != std::wstring::npos) ? exePath.substr(0, slash) : L".";

	wchar_t appDataBuf[MAX_PATH] = {};
	if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, appDataBuf)))
	{
		appDataDir = std::wstring(appDataBuf) + L"\\DTEK Monitor";
	}
	else
	{
		appDataDir = exeDir + L"\\data";
	}
	ensureDir(appDataDir);
	activeConfigPath = exeDir + L"\\dtek_monitor_settings.json";
}

void SettingsManager::ensureDir(const std::wstring& dirPath) const
{
	SHCreateDirectoryExW(nullptr, dirPath.c_str(), nullptr);
}

bool SettingsManager::readFileUtf8(const std::wstring& path, std::string& outText) const
{
	std::ifstream file(path, std::ios::binary);
	if (!file.is_open())
	{
		return false;
	}
	std::ostringstream ss;
	ss << file.rdbuf();
	outText = ss.str();
	return true;
}

bool SettingsManager::writeFileUtf8(const std::wstring& path, const std::string& text) const
{
	size_t slash = path.find_last_of(L"\\/");
	if (slash != std::wstring::npos)
	{
		ensureDir(path.substr(0, slash));
	}
	std::ofstream file(path, std::ios::binary | std::ios::trunc);
	if (!file.is_open())
	{
		return false;
	}
	file.write(text.data(), (std::streamsize)text.size());
	return file.good();
}

static void parseAddressJson(const Json& j, AddressProfile& p)
{
	if (j.contains("id") && j["id"].is_string() && !j["id"].get<std::string>().empty()) p.id = j["id"].get<std::string>();
	if (j.contains("label") && j["label"].is_string()) p.label = j["label"].get<std::string>();
	if (j.contains("region") && j["region"].is_string()) p.region = j["region"].get<std::string>();
	if (j.contains("city") && j["city"].is_string()) p.city = j["city"].get<std::string>();
	if (j.contains("street") && j["street"].is_string()) p.street = j["street"].get<std::string>();
	if (j.contains("house") && j["house"].is_string()) p.house = j["house"].get<std::string>();
	if (j.contains("fallbackGroup") && j["fallbackGroup"].is_string()) p.fallbackGroup = j["fallbackGroup"].get<std::string>();
	if (j.contains("displayGroupMode") && j["displayGroupMode"].is_string()) p.displayGroupMode = j["displayGroupMode"].get<std::string>();
	if (j.contains("notifyGroupMode") && j["notifyGroupMode"].is_string()) p.notifyGroupMode = j["notifyGroupMode"].get<std::string>();
	if (j.contains("notificationsEnabled") && j["notificationsEnabled"].is_boolean()) p.notificationsEnabled = j["notificationsEnabled"].get<bool>();
	if (j.contains("notifyMinutesBefore") && j["notifyMinutesBefore"].is_number_integer()) p.notifyMinutesBefore = j["notifyMinutesBefore"].get<int>();
	if (j.contains("notifySoundEnabled") && j["notifySoundEnabled"].is_boolean()) p.notifySoundEnabled = j["notifySoundEnabled"].get<bool>();
	if (j.contains("notifySoundFile") && j["notifySoundFile"].is_string()) p.notifySoundFile = j["notifySoundFile"].get<std::string>();
	if (j.contains("restoreNotificationsEnabled") && j["restoreNotificationsEnabled"].is_boolean()) p.restoreNotificationsEnabled = j["restoreNotificationsEnabled"].get<bool>();
	if (j.contains("restoreNotifyMinutesBefore") && j["restoreNotifyMinutesBefore"].is_number_integer()) p.restoreNotifyMinutesBefore = j["restoreNotifyMinutesBefore"].get<int>();
	if (j.contains("restoreNotifySoundEnabled") && j["restoreNotifySoundEnabled"].is_boolean()) p.restoreNotifySoundEnabled = j["restoreNotifySoundEnabled"].get<bool>();
	if (j.contains("restoreNotifySoundFile") && j["restoreNotifySoundFile"].is_string()) p.restoreNotifySoundFile = j["restoreNotifySoundFile"].get<std::string>();
	if (j.contains("restoreNotifyGroupMode") && j["restoreNotifyGroupMode"].is_string()) p.restoreNotifyGroupMode = j["restoreNotifyGroupMode"].get<std::string>();
	if (j.contains("scheduleChangeNotifyEnabled") && j["scheduleChangeNotifyEnabled"].is_boolean()) p.scheduleChangeNotifyEnabled = j["scheduleChangeNotifyEnabled"].get<bool>();
	if (j.contains("scheduleChangeSoundEnabled") && j["scheduleChangeSoundEnabled"].is_boolean()) p.scheduleChangeSoundEnabled = j["scheduleChangeSoundEnabled"].get<bool>();
	if (j.contains("scheduleChangeSoundFile") && j["scheduleChangeSoundFile"].is_string()) p.scheduleChangeSoundFile = j["scheduleChangeSoundFile"].get<std::string>();

	if (p.notifyMinutesBefore < 1) p.notifyMinutesBefore = 1;
	if (p.notifyMinutesBefore > 180) p.notifyMinutesBefore = 180;
	if (p.restoreNotifyMinutesBefore < 0) p.restoreNotifyMinutesBefore = 0;
	if (p.restoreNotifyMinutesBefore > 180) p.restoreNotifyMinutesBefore = 180;
	if (p.displayGroupMode.empty()) p.displayGroupMode = "all";
	if (p.notifyGroupMode.empty()) p.notifyGroupMode = "all";
	if (p.restoreNotifyGroupMode.empty()) p.restoreNotifyGroupMode = "all";
}

static Json serializeAddressJson(const AddressProfile& p)
{
	Json a;
	a["id"] = p.id;
	a["label"] = p.label;
	a["region"] = p.region;
	a["city"] = p.city;
	a["street"] = p.street;
	a["house"] = p.house;
	a["fallbackGroup"] = p.fallbackGroup;
	a["displayGroupMode"] = p.displayGroupMode;
	a["notifyGroupMode"] = p.notifyGroupMode;
	a["notificationsEnabled"] = p.notificationsEnabled;
	a["notifyMinutesBefore"] = p.notifyMinutesBefore;
	a["notifySoundEnabled"] = p.notifySoundEnabled;
	a["notifySoundFile"] = p.notifySoundFile;
	a["restoreNotificationsEnabled"] = p.restoreNotificationsEnabled;
	a["restoreNotifyMinutesBefore"] = p.restoreNotifyMinutesBefore;
	a["restoreNotifySoundEnabled"] = p.restoreNotifySoundEnabled;
	a["restoreNotifySoundFile"] = p.restoreNotifySoundFile;
	a["restoreNotifyGroupMode"] = p.restoreNotifyGroupMode;
	a["scheduleChangeNotifyEnabled"] = p.scheduleChangeNotifyEnabled;
	a["scheduleChangeSoundEnabled"] = p.scheduleChangeSoundEnabled;
	a["scheduleChangeSoundFile"] = p.scheduleChangeSoundFile;
	return a;
}

static void parseSettingsJson(const Json& j, AppSettings& s)
{
	if (j.contains("refreshMinutes") && j["refreshMinutes"].is_number_integer()) s.refreshMinutes = j["refreshMinutes"].get<int>();
	if (j.contains("minimizeToTray") && j["minimizeToTray"].is_boolean()) s.minimizeToTray = j["minimizeToTray"].get<bool>();
	if (j.contains("autoStart") && j["autoStart"].is_boolean()) s.autoStart = j["autoStart"].get<bool>();
	if (j.contains("language") && j["language"].is_string()) s.language = j["language"].get<std::string>();
	if (j.contains("theme") && j["theme"].is_string()) s.theme = j["theme"].get<std::string>();
	if (j.contains("uiScalePercent") && j["uiScalePercent"].is_number_integer()) s.uiScalePercent = j["uiScalePercent"].get<int>();
	if (j.contains("activeAddressIndex") && j["activeAddressIndex"].is_number_integer()) s.activeAddressIndex = j["activeAddressIndex"].get<int>();

	s.addresses.clear();
	if (j.contains("addresses") && j["addresses"].is_array() && !j["addresses"].empty())
	{
		for (size_t i = 0; i < j["addresses"].size(); i++)
		{
			if (j["addresses"][i].is_object())
			{
				AddressProfile p;
				p.id = "addr_" + std::to_string(i + 1);
				parseAddressJson(j["addresses"][i], p);
				s.addresses.push_back(p);
			}
		}
	}
	else
	{
		// Legacy v1.2.x flat settings migration
		AddressProfile legacy;
		legacy.id = "addr_1";
		parseAddressJson(j, legacy);
		s.addresses.push_back(legacy);
		s.activeAddressIndex = 0;
	}

	s.ensureAtLeastOneAddress();

	if (s.refreshMinutes < 2) s.refreshMinutes = 2;
	if (s.refreshMinutes > 120) s.refreshMinutes = 120;
	if (s.language != "en") s.language = "uk";
	if (s.theme != "light") s.theme = "dark";
	if (s.uiScalePercent != 0 && (s.uiScalePercent < 75 || s.uiScalePercent > 200)) s.uiScalePercent = 0;
}

bool SettingsManager::loadSettings(AppSettings& outSettings)
{
	std::wstring primary = exeDir + L"\\dtek_monitor_settings.json";
	std::wstring fallback = appDataDir + L"\\dtek_monitor_settings.json";

	std::string text;
	std::wstring chosen = primary;
	if (!readFileUtf8(primary, text))
	{
		if (!readFileUtf8(fallback, text))
		{
			activeConfigPath = primary;
			return false;
		}
		chosen = fallback;
	}

	try
	{
		Json j = Json::parse(text);
		AppSettings loaded;
		parseSettingsJson(j, loaded);
		if (!loaded.isComplete())
		{
			activeConfigPath = primary;
			return false;
		}
		loaded.autoStart = getWindowsAutoStart() || loaded.autoStart;
		outSettings = loaded;
		activeConfigPath = chosen;
		return true;
	}
	catch (...)
	{
		activeConfigPath = primary;
		return false;
	}
}

bool SettingsManager::saveSettings(const AppSettings& settings)
{
	Json j;
	j["refreshMinutes"] = settings.refreshMinutes;
	j["minimizeToTray"] = settings.minimizeToTray;
	j["autoStart"] = settings.autoStart;
	j["language"] = settings.language;
	j["theme"] = settings.theme;
	j["uiScalePercent"] = settings.uiScalePercent;
	j["activeAddressIndex"] = settings.activeAddressIndex;

	Json addrArr = Json::array();
	for (size_t i = 0; i < settings.addresses.size(); i++)
	{
		addrArr.push_back(serializeAddressJson(settings.addresses[i]));
	}
	j["addresses"] = addrArr;

	setWindowsAutoStart(settings.autoStart);

	std::string serialized = j.dump(2);
	std::wstring primary = exeDir + L"\\dtek_monitor_settings.json";
	if (writeFileUtf8(primary, serialized))
	{
		activeConfigPath = primary;
		return true;
	}

	std::wstring fallback = appDataDir + L"\\dtek_monitor_settings.json";
	if (writeFileUtf8(fallback, serialized))
	{
		activeConfigPath = fallback;
		return true;
	}
	return false;
}

std::string SettingsManager::getConfigPathUtf8() const
{
	return ScheduleProcessor::wideToUtf8(activeConfigPath);
}

std::wstring SettingsManager::getWebViewUserDataDir() const
{
	std::wstring dir = appDataDir + L"\\WebView2Cache";
	ensureDir(dir);
	return dir;
}

bool SettingsManager::loadDirectoryCache(const std::string& regionId, AddressDirectory& outDir) const
{
	std::wstring path = appDataDir + L"\\dir-cache-" + ScheduleProcessor::utf8ToWide(regionId) + L".json";
	std::string text;
	if (!readFileUtf8(path, text))
	{
		return false;
	}
	try
	{
		Json j = Json::parse(text);
		long long savedAt = j.value("savedAt", 0LL);
		long long now = (long long)std::time(nullptr);
		if (now - savedAt > 7LL * 24 * 3600)
		{
			return false;
		}
		AddressDirectory dir;
		dir.regionId = regionId;
		dir.hasCity = j.value("hasCity", true);
		if (j.contains("cities") && j["cities"].is_array())
		{
			for (size_t i = 0; i < j["cities"].size(); i++)
			{
				if (j["cities"][i].is_string())
				{
					dir.cities.push_back(j["cities"][i].get<std::string>());
				}
			}
		}
		if (j.contains("streetsByCity") && j["streetsByCity"].is_object())
		{
			for (auto it = j["streetsByCity"].begin(); it != j["streetsByCity"].end(); ++it)
			{
				if (it.value().is_array())
				{
					std::vector<std::string> list;
					for (size_t k = 0; k < it.value().size(); k++)
					{
						if (it.value()[k].is_string())
						{
							list.push_back(it.value()[k].get<std::string>());
						}
					}
					dir.streetsByCity[it.key()] = list;
				}
			}
		}
		if (!dir.cities.empty())
		{
			dir.loaded = true;
			outDir = dir;
			return true;
		}
	}
	catch (...)
	{
	}
	return false;
}

void SettingsManager::saveDirectoryCache(const AddressDirectory& dir) const
{
	if (!dir.loaded || dir.regionId.empty())
	{
		return;
	}
	Json j;
	j["savedAt"] = (long long)std::time(nullptr);
	j["hasCity"] = dir.hasCity;
	j["cities"] = dir.cities;
	j["streetsByCity"] = dir.streetsByCity;

	std::wstring path = appDataDir + L"\\dir-cache-" + ScheduleProcessor::utf8ToWide(dir.regionId) + L".json";
	writeFileUtf8(path, j.dump());
}

static std::wstring sanitizeCacheId(const std::string& id)
{
	std::string safe;
	for (size_t i = 0; i < id.size(); i++)
	{
		char c = id[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')
		{
			safe.push_back(c);
		}
	}
	if (safe.empty()) safe = "addr_1";
	return ScheduleProcessor::utf8ToWide(safe);
}

bool SettingsManager::loadScheduleCache(const AddressProfile& profile, std::string& outRawJson) const
{
	std::wstring path = appDataDir + L"\\schedule-cache-" + sanitizeCacheId(profile.id) + L".json";
	std::string text;
	if (!readFileUtf8(path, text))
	{
		// Fallback to legacy single-address cache
		std::wstring legacyPath = appDataDir + L"\\last-raw-schedule.json";
		if (!readFileUtf8(legacyPath, text))
		{
			return false;
		}
	}
	try
	{
		Json j = Json::parse(text);
		if (j.value("region", "") == profile.region &&
			j.value("city", "") == profile.city &&
			j.value("street", "") == profile.street &&
			j.value("house", "") == profile.house &&
			j.contains("raw"))
		{
			outRawJson = j["raw"].dump();
			return true;
		}
	}
	catch (...)
	{
	}
	return false;
}

void SettingsManager::saveScheduleCache(const AddressProfile& profile, const std::string& rawJson) const
{
	try
	{
		Json wrap;
		wrap["region"] = profile.region;
		wrap["city"] = profile.city;
		wrap["street"] = profile.street;
		wrap["house"] = profile.house;
		wrap["raw"] = Json::parse(rawJson);
		std::wstring path = appDataDir + L"\\schedule-cache-" + sanitizeCacheId(profile.id) + L".json";
		writeFileUtf8(path, wrap.dump());
	}
	catch (...)
	{
	}
}

bool SettingsManager::getWindowsAutoStart() const
{
	HKEY hKey = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) != ERROR_SUCCESS)
	{
		return false;
	}
	DWORD type = 0;
	DWORD size = 0;
	bool exists = (RegQueryValueExW(hKey, L"DTEK Monitor", nullptr, &type, nullptr, &size) == ERROR_SUCCESS);
	RegCloseKey(hKey);
	return exists;
}

void SettingsManager::setWindowsAutoStart(bool enabled) const
{
	HKEY hKey = nullptr;
	if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hKey) != ERROR_SUCCESS)
	{
		return;
	}
	if (enabled)
	{
		std::wstring cmd = L"\"" + exePath + L"\" --autostart";
		RegSetValueExW(
			hKey,
			L"DTEK Monitor",
			0,
			REG_SZ,
			(const BYTE*)cmd.c_str(),
			(DWORD)((cmd.size() + 1) * sizeof(wchar_t))
		);
	}
	else
	{
		RegDeleteValueW(hKey, L"DTEK Monitor");
	}
	RegCloseKey(hKey);
}
