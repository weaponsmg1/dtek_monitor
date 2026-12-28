#include "Models.h"
#include "windows.h"
#include "algorithm"
#include "cmath"
#include "cstdio"
#include "sstream"
#include "set"
#include "vendor/json/json.hpp"

using Json = nlohmann::json;

AddressProfile::AddressProfile()
{
	id = "addr_1";
	label = "";
	region = "krem";
	city = "";
	street = "";
	house = "";
	fallbackGroup = "";
	displayGroupMode = "all";
	notifyGroupMode = "all";
	notificationsEnabled = true;
	notifyMinutesBefore = 10;
	notifySoundEnabled = true;
	notifySoundFile = "";
	restoreNotificationsEnabled = false;
	restoreNotifyMinutesBefore = 10;
	restoreNotifySoundEnabled = true;
	restoreNotifySoundFile = "";
	restoreNotifyGroupMode = "all";
	scheduleChangeNotifyEnabled = true;
	scheduleChangeSoundEnabled = true;
	scheduleChangeSoundFile = "";
}

bool AddressProfile::isComplete() const
{
	RegionInfo reg = ScheduleProcessor::getRegionById(region);
	bool cityOk = !reg.hasCity || !ScheduleProcessor::trim(city).empty();
	bool streetOk = !ScheduleProcessor::trim(street).empty();
	bool houseOk = !ScheduleProcessor::trim(house).empty();
	return cityOk && streetOk && houseOk;
}

std::string AddressProfile::getDisplayName() const
{
	std::string lbl = ScheduleProcessor::trim(label);
	if (!lbl.empty())
	{
		return lbl;
	}
	std::string st = ScheduleProcessor::trim(street);
	std::string hs = ScheduleProcessor::trim(house);
	if (!st.empty() && !hs.empty())
	{
		return st + ", " + hs;
	}
	if (!st.empty())
	{
		return st;
	}
	return u8"Нова адреса";
}

std::string AddressProfile::getFullAddress() const
{
	RegionInfo reg = ScheduleProcessor::getRegionById(region);
	std::string effCity = reg.hasCity ? ScheduleProcessor::trim(city) : reg.fixedCity;
	std::string st = ScheduleProcessor::trim(street);
	std::string hs = ScheduleProcessor::trim(house);
	std::string out;
	if (!effCity.empty()) out += effCity;
	if (!st.empty()) out += (out.empty() ? "" : ", ") + st;
	if (!hs.empty()) out += (out.empty() ? "" : ", ") + hs;
	return out;
}

AppSettings::AppSettings()
{
	AddressProfile def;
	def.id = "addr_1";
	addresses.push_back(def);
	activeAddressIndex = 0;

	refreshMinutes = 10;
	minimizeToTray = true;
	autoStart = false;
	language = "uk";
	theme = "dark";
	uiScalePercent = 0;
}

void AppSettings::ensureAtLeastOneAddress()
{
	if (addresses.empty())
	{
		AddressProfile def;
		def.id = "addr_1";
		addresses.push_back(def);
	}
	if (activeAddressIndex < 0 || activeAddressIndex >= (int)addresses.size())
	{
		activeAddressIndex = 0;
	}
}

AddressProfile& AppSettings::activeAddress()
{
	ensureAtLeastOneAddress();
	return addresses[(size_t)activeAddressIndex];
}

const AddressProfile& AppSettings::activeAddress() const
{
	static AddressProfile emptyFallback;
	if (addresses.empty())
	{
		return emptyFallback;
	}
	int idx = activeAddressIndex;
	if (idx < 0 || idx >= (int)addresses.size())
	{
		idx = 0;
	}
	return addresses[(size_t)idx];
}

int AppSettings::findAddressIndexById(const std::string& id) const
{
	for (size_t i = 0; i < addresses.size(); i++)
	{
		if (addresses[i].id == id)
		{
			return (int)i;
		}
	}
	return -1;
}

std::string AppSettings::generateNextAddressId() const
{
	int maxNum = 0;
	for (size_t i = 0; i < addresses.size(); i++)
	{
		const std::string& aid = addresses[i].id;
		if (aid.rfind("addr_", 0) == 0)
		{
			try
			{
				int n = std::stoi(aid.substr(5));
				if (n > maxNum) maxNum = n;
			}
			catch (...)
			{
			}
		}
	}
	return "addr_" + std::to_string(maxNum + 1);
}

bool AppSettings::isComplete() const
{
	for (size_t i = 0; i < addresses.size(); i++)
	{
		if (addresses[i].isComplete())
		{
			return true;
		}
	}
	return false;
}

DayStats::DayStats()
{
	offMinutes = 0;
	maybeMinutes = 0;
	onMinutes = 1440;
}

TransitionInfo::TransitionInfo()
{
	valid = false;
	schedulePowerOffNow = false;
	nextChangeIsTomorrow = false;
	minutesUntilChange = 0;
	nextAction = "outage";
	nextOutageIsTomorrow = false;
	minutesUntilNextOutage = 0;
}

CurrentOutageInfo::CurrentOutageInfo()
{
	isOutage = false;
	source = "schedule";
}

ScheduleData::ScheduleData()
{
	ok = false;
	hasMultipleGroups = false;
}

AddressDirectory::AddressDirectory()
{
	loaded = false;
	hasCity = true;
}

std::vector<RegionInfo> ScheduleProcessor::getRegions()
{
	std::vector<RegionInfo> list;

	RegionInfo krem;
	krem.id = "krem";
	krem.nameUk = u8"Київська область";
	krem.operatorUk = u8"ДТЕК Київські регіональні електромережі";
	krem.nameEn = "Kyiv Oblast";
	krem.operatorEn = "DTEK Kyiv Regional Grids";
	krem.siteUrl = "https://www.dtek-krem.com.ua/ua/shutdowns";
	krem.hasCity = true;
	krem.fixedCity = "";
	list.push_back(krem);

	RegionInfo kem;
	kem.id = "kem";
	kem.nameUk = u8"м. Київ";
	kem.operatorUk = u8"ДТЕК Київські електромережі";
	kem.nameEn = "Kyiv City";
	kem.operatorEn = "DTEK Kyiv Grids";
	kem.siteUrl = "https://www.dtek-kem.com.ua/ua/shutdowns";
	kem.hasCity = false;
	kem.fixedCity = u8"м. Київ";
	list.push_back(kem);

	RegionInfo oem;
	oem.id = "oem";
	oem.nameUk = u8"Одеська область";
	oem.operatorUk = u8"ДТЕК Одеські електромережі";
	oem.nameEn = "Odesa Oblast";
	oem.operatorEn = "DTEK Odesa Grids";
	oem.siteUrl = "https://www.dtek-oem.com.ua/ua/shutdowns";
	oem.hasCity = true;
	oem.fixedCity = "";
	list.push_back(oem);

	RegionInfo dnem;
	dnem.id = "dnem";
	dnem.nameUk = u8"Дніпропетровська область";
	dnem.operatorUk = u8"ДТЕК Дніпровські електромережі";
	dnem.nameEn = "Dnipropetrovsk Oblast";
	dnem.operatorEn = "DTEK Dnipro Grids";
	dnem.siteUrl = "https://www.dtek-dnem.com.ua/ua/shutdowns";
	dnem.hasCity = true;
	dnem.fixedCity = "";
	list.push_back(dnem);

	RegionInfo dem;
	dem.id = "dem";
	dem.nameUk = u8"Донецька область";
	dem.operatorUk = u8"ДТЕК Донецькі електромережі";
	dem.nameEn = "Donetsk Oblast";
	dem.operatorEn = "DTEK Donetsk Grids";
	dem.siteUrl = "https://www.dtek-dem.com.ua/ua/shutdowns";
	dem.hasCity = true;
	dem.fixedCity = "";
	list.push_back(dem);

	return list;
}

RegionInfo ScheduleProcessor::getRegionById(const std::string& regionId)
{
	std::string target = toLowerUtf8(trim(regionId));
	std::vector<RegionInfo> list = getRegions();
	for (size_t i = 0; i < list.size(); i++)
	{
		if (list[i].id == target)
		{
			return list[i];
		}
	}
	return list[0];
}

std::wstring ScheduleProcessor::utf8ToWide(const std::string& utf8)
{
	if (utf8.empty())
	{
		return L"";
	}
	int len = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), nullptr, 0);
	if (len <= 0)
	{
		return L"";
	}
	std::wstring out((size_t)len, L'\0');
	MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), &out[0], len);
	return out;
}

std::string ScheduleProcessor::wideToUtf8(const std::wstring& wide)
{
	if (wide.empty())
	{
		return "";
	}
	int len = WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), nullptr, 0, nullptr, nullptr);
	if (len <= 0)
	{
		return "";
	}
	std::string out((size_t)len, '\0');
	WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), (int)wide.size(), &out[0], len, nullptr, nullptr);
	return out;
}

std::string ScheduleProcessor::toLowerUtf8(const std::string& input)
{
	if (input.empty())
	{
		return "";
	}
	std::wstring w = utf8ToWide(input);
	if (w.empty())
	{
		return input;
	}
	CharLowerBuffW(&w[0], (DWORD)w.size());
	return wideToUtf8(w);
}

std::string ScheduleProcessor::trim(const std::string& input)
{
	size_t start = 0;
	while (start < input.size() && (unsigned char)input[start] <= 32)
	{
		start++;
	}
	size_t end = input.size();
	while (end > start && (unsigned char)input[end - 1] <= 32)
	{
		end--;
	}
	return input.substr(start, end - start);
}

std::string ScheduleProcessor::stripGeoPrefix(const std::string& lowerInput)
{
	static const char* prefixes[] =
	{
		u8"м.", u8"с.", u8"смт.", u8"смт ", u8"сел.", u8"вул.", u8"пров.",
		u8"просп.", u8"пр-т.", u8"пр-т ", u8"пл.", u8"бульв.", u8"бул.",
		u8"узвіз ", u8"дорога ", u8"шосе ", u8"туп.", u8"наб."
	};
	std::string s = trim(lowerInput);
	for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++)
	{
		std::string p(prefixes[i]);
		if (s.size() >= p.size() && s.compare(0, p.size(), p) == 0)
		{
			return trim(s.substr(p.size()));
		}
	}
	return s;
}

std::vector<std::string> ScheduleProcessor::filterSuggestions(const std::vector<std::string>& list, const std::string& query, size_t maxItems)
{
	std::vector<std::string> result;
	if (list.empty())
	{
		return result;
	}
	std::string q = toLowerUtf8(trim(query));
	if (q.empty())
	{
		size_t count = list.size() < maxItems ? list.size() : maxItems;
		result.assign(list.begin(), list.begin() + count);
		return result;
	}

	std::vector<std::string> exact;
	std::vector<std::string> prefixName;
	std::vector<std::string> prefixFull;
	std::vector<std::string> contains;

	for (size_t i = 0; i < list.size(); i++)
	{
		const std::string& item = list[i];
		std::string lower = toLowerUtf8(item);
		std::string stripped = stripGeoPrefix(lower);

		if (lower == q || stripped == q)
		{
			exact.push_back(item);
		}
		else if (stripped.rfind(q, 0) == 0)
		{
			prefixName.push_back(item);
		}
		else if (lower.rfind(q, 0) == 0)
		{
			prefixFull.push_back(item);
		}
		else if (lower.find(q) != std::string::npos)
		{
			contains.push_back(item);
		}
	}

	auto appendUpTo = [&](const std::vector<std::string>& src)
	{
		for (size_t i = 0; i < src.size() && result.size() < maxItems; i++)
		{
			result.push_back(src[i]);
		}
	};

	appendUpTo(exact);
	appendUpTo(prefixName);
	appendUpTo(prefixFull);
	appendUpTo(contains);
	return result;
}

std::string ScheduleProcessor::pad2(int val)
{
	char buf[16];
	std::snprintf(buf, sizeof(buf), "%02d", val);
	return std::string(buf);
}

static bool isLastSundayOrAfterUtc(int year, int month, int day, int hourUtc)
{
	// Find day of week of last day of month (0=Sun..6=Sat)
	std::tm lastDay = {};
	lastDay.tm_year = year - 1900;
	lastDay.tm_mon = month - 1;
	lastDay.tm_mday = 31;
	lastDay.tm_hour = 12;
	std::time_t t = _mkgmtime(&lastDay);
	std::tm g = {};
	gmtime_s(&g, &t);
	int lastSunday = 31 - g.tm_wday;
	if (day > lastSunday)
	{
		return true;
	}
	if (day < lastSunday)
	{
		return false;
	}
	return hourUtc >= 1;
}

static int getKyivUtcOffsetSeconds(long long epochSeconds)
{
	std::time_t raw = (std::time_t)epochSeconds;
	std::tm utc = {};
	gmtime_s(&utc, &raw);
	int year = utc.tm_year + 1900;
	int month = utc.tm_mon + 1;
	int day = utc.tm_mday;
	int hour = utc.tm_hour;

	// Ukraine DST: last Sunday of March 01:00 UTC -> last Sunday of October 01:00 UTC (UTC+3), else UTC+2
	bool isDst = false;
	if (month > 3 && month < 10)
	{
		isDst = true;
	}
	else if (month == 3)
	{
		isDst = isLastSundayOrAfterUtc(year, 3, day, hour);
	}
	else if (month == 10)
	{
		isDst = !isLastSundayOrAfterUtc(year, 10, day, hour);
	}
	return isDst ? 3 * 3600 : 2 * 3600;
}

KyivDateTime ScheduleProcessor::getKyivDateTimeFromEpoch(long long epochSeconds)
{
	int offset = getKyivUtcOffsetSeconds(epochSeconds);
	std::time_t shifted = (std::time_t)(epochSeconds + offset);
	std::tm t = {};
	gmtime_s(&t, &shifted);

	KyivDateTime out;
	out.year = t.tm_year + 1900;
	out.month = t.tm_mon + 1;
	out.day = t.tm_mday;
	out.hour = t.tm_hour;
	out.minute = t.tm_min;
	out.second = t.tm_sec;

	std::string shortYear = pad2(out.year % 100);
	out.isoDate = std::to_string(out.year) + "-" + pad2(out.month) + "-" + pad2(out.day);
	out.shortDate = pad2(out.day) + "." + pad2(out.month) + "." + shortYear;
	out.fullDate = pad2(out.day) + "." + pad2(out.month) + "." + std::to_string(out.year);
	return out;
}

KyivDateTime ScheduleProcessor::getCurrentKyivDateTime()
{
	std::time_t now = std::time(nullptr);
	return getKyivDateTimeFromEpoch((long long)now);
}

std::string ScheduleProcessor::formatLocalNowDisplay()
{
	std::time_t now = std::time(nullptr);
	std::tm loc = {};
	localtime_s(&loc, &now);
	return pad2(loc.tm_mday) + "." + pad2(loc.tm_mon + 1) + "." + std::to_string(loc.tm_year + 1900) +
		", " + pad2(loc.tm_hour) + ":" + pad2(loc.tm_min) + ":" + pad2(loc.tm_sec);
}

GroupInfo ScheduleProcessor::normalizeGroupKey(const std::string& rawGroup, const std::map<std::string, std::string>& schNames)
{
	GroupInfo info;
	std::string raw = trim(rawGroup);
	if (raw.empty())
	{
		return info;
	}

	std::string key = raw;
	bool digitsOnly = true;
	for (size_t i = 0; i < raw.size(); i++)
	{
		char c = raw[i];
		if (!((c >= '0' && c <= '9') || c == '.'))
		{
			digitsOnly = false;
			break;
		}
	}

	if (digitsOnly)
	{
		key = "GPV" + raw;
	}
	else
	{
		std::string lower = toLowerUtf8(raw);
		std::string prefixUk = u8"черга ";
		if (lower.rfind(prefixUk, 0) == 0)
		{
			key = "GPV" + trim(raw.substr(prefixUk.size()));
		}
	}

	info.groupKey = key;
	auto it = schNames.find(key);
	if (it != schNames.end() && !trim(it->second).empty())
	{
		info.groupLabel = trim(it->second);
	}
	else if (key.size() > 3 && (key.rfind("GPV", 0) == 0 || key.rfind("gpv", 0) == 0))
	{
		info.groupLabel = std::string(u8"Черга ") + key.substr(3);
	}
	else
	{
		info.groupLabel = key;
	}
	return info;
}

std::vector<GroupInfo> ScheduleProcessor::normalizeGroupList(const std::vector<std::string>& rawGroups, const std::map<std::string, std::string>& schNames)
{
	std::vector<GroupInfo> out;
	std::set<std::string> seen;
	for (size_t i = 0; i < rawGroups.size(); i++)
	{
		GroupInfo g = normalizeGroupKey(rawGroups[i], schNames);
		std::string lowerKey = toLowerUtf8(g.groupKey);
		if (!lowerKey.empty() && seen.find(lowerKey) == seen.end())
		{
			seen.insert(lowerKey);
			out.push_back(g);
		}
	}
	return out;
}

std::string ScheduleProcessor::formatGroupLabelForLang(const std::string& groupKey, const std::string& groupLabel, const std::string& lang)
{
	if (groupKey.empty() && groupLabel.empty())
	{
		return u8"—";
	}
	std::string src = !groupKey.empty() ? groupKey : groupLabel;
	std::string num = src;
	if (num.size() > 3 && (num.rfind("GPV", 0) == 0 || num.rfind("gpv", 0) == 0))
	{
		num = num.substr(3);
	}
	else
	{
		std::string lower = toLowerUtf8(num);
		std::string pUk = u8"черга ";
		std::string pEn = "queue ";
		if (lower.rfind(pUk, 0) == 0)
		{
			num = trim(num.substr(pUk.size()));
		}
		else if (lower.rfind(pEn, 0) == 0)
		{
			num = trim(num.substr(pEn.size()));
		}
	}
	if (lang == "en")
	{
		return "Queue " + num;
	}
	return std::string(u8"Черга ") + num;
}

static std::string formatHalfHourIdx(int idx)
{
	int mins = idx * 30;
	int hh = mins / 60;
	int mm = mins % 60;
	return ScheduleProcessor::pad2(hh) + ":" + ScheduleProcessor::pad2(mm);
}

static std::string normalizeHouseKey(const std::string& s)
{
	std::string lower = ScheduleProcessor::toLowerUtf8(ScheduleProcessor::trim(s));
	std::string out;
	for (size_t i = 0; i < lower.size(); i++)
	{
		if ((unsigned char)lower[i] > 32)
		{
			out.push_back(lower[i]);
		}
	}
	return out;
}

static std::string normalizeSlotState(const std::string& raw)
{
	std::string s = ScheduleProcessor::toLowerUtf8(ScheduleProcessor::trim(raw));
	if (s == "yes" || s == "no" || s == "first" || s == "second" || s == "maybe" || s == "mfirst" || s == "msecond")
	{
		return s;
	}
	return "yes";
}

TransitionInfo ScheduleProcessor::computeTransitionFromSegments(const std::vector<bool>& todayOff, const std::vector<bool>& tomorrowOff, const KyivDateTime& nowKyiv)
{
	TransitionInfo res;
	if (todayOff.size() < 48)
	{
		return res;
	}
	res.valid = true;

	int currentMinutes = nowKyiv.hour * 60 + nowKyiv.minute;
	int currentSeg = currentMinutes / 30;
	if (currentSeg < 0) currentSeg = 0;
	if (currentSeg > 47) currentSeg = 47;

	std::vector<bool> combined = todayOff;
	if (tomorrowOff.size() >= 48)
	{
		combined.insert(combined.end(), tomorrowOff.begin(), tomorrowOff.begin() + 48);
	}

	bool isOffNow = combined[currentSeg];
	res.schedulePowerOffNow = isOffNow;
	res.nextAction = isOffNow ? "restore" : "outage";

	int changeSeg = -1;
	for (int s = currentSeg + 1; s < (int)combined.size(); s++)
	{
		if (combined[s] != isOffNow)
		{
			changeSeg = s;
			break;
		}
	}

	int nextOutageSeg = -1;
	for (int s = currentSeg + 1; s < (int)combined.size(); s++)
	{
		if (combined[s] && !combined[s - 1])
		{
			nextOutageSeg = s;
			break;
		}
	}

	if (changeSeg != -1)
	{
		int targetAbs = changeSeg * 30;
		res.nextChangeIsTomorrow = changeSeg >= 48;
		int dispSeg = res.nextChangeIsTomorrow ? (changeSeg - 48) : changeSeg;
		res.nextChangeTime = formatHalfHourIdx(dispSeg);
		res.minutesUntilChange = targetAbs > currentMinutes ? (targetAbs - currentMinutes) : 0;
	}

	if (nextOutageSeg != -1)
	{
		int targetAbs = nextOutageSeg * 30;
		res.nextOutageIsTomorrow = nextOutageSeg >= 48;
		int dispSeg = res.nextOutageIsTomorrow ? (nextOutageSeg - 48) : nextOutageSeg;
		res.nextOutageTime = formatHalfHourIdx(dispSeg);
		res.minutesUntilNextOutage = targetAbs > currentMinutes ? (targetAbs - currentMinutes) : 0;
	}

	return res;
}

static std::string jsonStr(const Json& obj, const char* key)
{
	if (obj.is_object() && obj.contains(key))
	{
		const Json& v = obj[key];
		if (v.is_string())
		{
			return v.get<std::string>();
		}
		if (v.is_number_integer())
		{
			return std::to_string(v.get<long long>());
		}
	}
	return "";
}

ScheduleData ScheduleProcessor::normalizeRawJson(const std::string& rawJsonText, const AddressProfile& config)
{
	ScheduleData data;
	RegionInfo region = getRegionById(config.region);
	data.regionId = region.id;
	data.city = region.hasCity ? config.city : region.fixedCity;
	data.street = config.street;
	data.house = config.house;
	data.fetchedAtDisplay = formatLocalNowDisplay();

	Json root;
	try
	{
		root = Json::parse(rawJsonText);
	}
	catch (...)
	{
		data.warnings.push_back("Invalid JSON payload from DTEK.");
		return data;
	}

	// Preset sch_names & time_zone
	std::map<std::string, std::string> schNames;
	std::map<std::string, std::vector<std::string>> timeZones;
	if (root.contains("preset") && root["preset"].is_object())
	{
		const Json& preset = root["preset"];
		if (preset.contains("sch_names") && preset["sch_names"].is_object())
		{
			for (auto it = preset["sch_names"].begin(); it != preset["sch_names"].end(); ++it)
			{
				if (it.value().is_string())
				{
					schNames[it.key()] = it.value().get<std::string>();
				}
			}
		}
		if (preset.contains("time_zone") && preset["time_zone"].is_object())
		{
			for (auto it = preset["time_zone"].begin(); it != preset["time_zone"].end(); ++it)
			{
				if (it.value().is_array())
				{
					std::vector<std::string> arr;
					for (size_t k = 0; k < it.value().size(); k++)
					{
						if (it.value()[k].is_string())
						{
							arr.push_back(it.value()[k].get<std::string>());
						}
					}
					timeZones[it.key()] = arr;
				}
			}
		}
	}

	// Merge fact from page & ajax.fact
	Json factObj = Json::object();
	if (root.contains("fact") && root["fact"].is_object())
	{
		factObj = root["fact"];
	}
	Json ajaxObj = Json::object();
	if (root.contains("ajax") && root["ajax"].is_object())
	{
		ajaxObj = root["ajax"];
		if (ajaxObj.contains("fact") && ajaxObj["fact"].is_object() &&
			ajaxObj["fact"].contains("data") && ajaxObj["fact"]["data"].is_object() &&
			!ajaxObj["fact"]["data"].empty())
		{
			Json mergedData = factObj.contains("data") && factObj["data"].is_object() ? factObj["data"] : Json::object();
			for (auto it = ajaxObj["fact"]["data"].begin(); it != ajaxObj["fact"]["data"].end(); ++it)
			{
				mergedData[it.key()] = it.value();
			}
			factObj = ajaxObj["fact"];
			factObj["data"] = mergedData;
		}
	}

	// Match house in ajax.data
	bool hasHouseRecord = false;
	Json houseRecord;
	if (ajaxObj.contains("data") && ajaxObj["data"].is_object())
	{
		const Json& houses = ajaxObj["data"];
		std::string exactKey = trim(config.house);
		if (houses.contains(exactKey) && houses[exactKey].is_object())
		{
			hasHouseRecord = true;
			houseRecord = houses[exactKey];
		}
		else
		{
			std::string normTarget = normalizeHouseKey(config.house);
			for (auto it = houses.begin(); it != houses.end(); ++it)
			{
				if (normalizeHouseKey(it.key()) == normTarget && it.value().is_object())
				{
					hasHouseRecord = true;
					houseRecord = it.value();
					break;
				}
			}
		}
	}

	// Groups
	std::vector<std::string> rawGroups;
	if (hasHouseRecord && houseRecord.contains("sub_type_reason"))
	{
		const Json& reasonArr = houseRecord["sub_type_reason"];
		if (reasonArr.is_array())
		{
			for (size_t i = 0; i < reasonArr.size(); i++)
			{
				if (reasonArr[i].is_string())
				{
					rawGroups.push_back(reasonArr[i].get<std::string>());
				}
			}
		}
		else if (reasonArr.is_string())
		{
			rawGroups.push_back(reasonArr.get<std::string>());
		}
	}
	if (rawGroups.empty() && !config.fallbackGroup.empty())
	{
		rawGroups.push_back(config.fallbackGroup);
	}

	data.groups = normalizeGroupList(rawGroups, schNames);
	data.hasMultipleGroups = data.groups.size() > 1;
	if (!data.groups.empty())
	{
		data.groupKey = data.groups[0].groupKey;
		data.groupLabel = data.groups[0].groupLabel;
	}

	data.factUpdatedAt = jsonStr(factObj, "update");

	// Parse fact.data days
	std::vector<long long> timestamps;
	if (factObj.contains("data") && factObj["data"].is_object())
	{
		for (auto it = factObj["data"].begin(); it != factObj["data"].end(); ++it)
		{
			try
			{
				long long ts = std::stoll(it.key());
				if (ts > 0)
				{
					timestamps.push_back(ts);
				}
			}
			catch (...)
			{
			}
		}
	}
	std::sort(timestamps.begin(), timestamps.end());

	long long todayTs = 0;
	if (factObj.contains("today") && factObj["today"].is_number_integer())
	{
		todayTs = factObj["today"].get<long long>();
	}
	else if (!timestamps.empty())
	{
		todayTs = timestamps[0];
	}

	KyivDateTime nowKyiv = getCurrentKyivDateTime();
	bool hasRealToday = false;
	for (size_t i = 0; i < timestamps.size(); i++)
	{
		if (getKyivDateTimeFromEpoch(timestamps[i]).isoDate == nowKyiv.isoDate)
		{
			hasRealToday = true;
			break;
		}
	}

	std::vector<GroupInfo> activeGroups = data.groups;
	if (activeGroups.empty())
	{
		GroupInfo emptyG;
		activeGroups.push_back(emptyG);
	}

	for (size_t i = 0; i < timestamps.size(); i++)
	{
		long long ts = timestamps[i];
		KyivDateTime dt = getKyivDateTimeFromEpoch(ts);
		if (hasRealToday && dt.isoDate < nowKyiv.isoDate)
		{
			continue;
		}

		const Json& dayGroups = factObj["data"][std::to_string(ts)];
		DaySchedule day;
		day.timestamp = ts;
		day.dateStr = dt.shortDate;
		day.fullDateStr = dt.fullDate;
		day.isoDate = dt.isoDate;
		day.isToday = hasRealToday ? (dt.isoDate == nowKyiv.isoDate) : (todayTs > 0 && ts == todayTs);
		day.isTomorrow = !day.isToday && (dt.isoDate > nowKyiv.isoDate || (todayTs > 0 && ts > todayTs && (ts - todayTs) <= 93600));

		for (size_t g = 0; g < activeGroups.size(); g++)
		{
			GroupSchedule gs;
			gs.groupKey = activeGroups[g].groupKey;
			gs.groupLabel = activeGroups[g].groupLabel;
			gs.hasGroupData = false;

			Json dayMap;
			if (dayGroups.is_object() && !gs.groupKey.empty())
			{
				if (dayGroups.contains(gs.groupKey) && dayGroups[gs.groupKey].is_object())
				{
					dayMap = dayGroups[gs.groupKey];
					gs.hasGroupData = true;
				}
				else
				{
					std::string lowerTarget = toLowerUtf8(gs.groupKey);
					for (auto it = dayGroups.begin(); it != dayGroups.end(); ++it)
					{
						if (toLowerUtf8(it.key()) == lowerTarget && it.value().is_object())
						{
							dayMap = it.value();
							gs.hasGroupData = true;
							break;
						}
					}
				}
			}

			std::vector<bool> offSegs(48, false);
			std::vector<bool> maybeSegs(48, false);

			for (int h = 0; h < 24; h++)
			{
				std::string k = std::to_string(h + 1);
				HourSlot slot;
				slot.hourIndex = h;
				slot.key = k;
				slot.label = pad2(h) + "-" + pad2(h + 1);
				slot.startTime = pad2(h) + ":00";
				slot.endTime = pad2(h + 1) + ":00";

				auto tzIt = timeZones.find(k);
				if (tzIt != timeZones.end() && tzIt->second.size() >= 3)
				{
					slot.label = tzIt->second[0];
					slot.startTime = tzIt->second[1];
					slot.endTime = tzIt->second[2];
				}

				std::string rawSt = "yes";
				if (gs.hasGroupData && dayMap.contains(k) && dayMap[k].is_string())
				{
					rawSt = dayMap[k].get<std::string>();
				}
				slot.state = normalizeSlotState(rawSt);
				gs.slots.push_back(slot);

				int fIdx = h * 2;
				int sIdx = h * 2 + 1;
				if (slot.state == "no")
				{
					offSegs[fIdx] = true;
					offSegs[sIdx] = true;
				}
				else if (slot.state == "first")
				{
					offSegs[fIdx] = true;
				}
				else if (slot.state == "second")
				{
					offSegs[sIdx] = true;
				}
				else if (slot.state == "maybe")
				{
					maybeSegs[fIdx] = true;
					maybeSegs[sIdx] = true;
				}
				else if (slot.state == "mfirst")
				{
					maybeSegs[fIdx] = true;
				}
				else if (slot.state == "msecond")
				{
					maybeSegs[sIdx] = true;
				}
			}

			gs.offSegments = offSegs;
			int startSeg = -1;
			for (int s = 0; s <= 48; s++)
			{
				bool isOff = s < 48 ? offSegs[s] : false;
				if (isOff && startSeg == -1)
				{
					startSeg = s;
				}
				else if (!isOff && startSeg != -1)
				{
					OutageInterval iv;
					iv.start = formatHalfHourIdx(startSeg);
					iv.end = formatHalfHourIdx(s);
					iv.startMinutes = startSeg * 30;
					iv.endMinutes = s * 30;
					iv.durationMinutes = (s - startSeg) * 30;
					gs.outageIntervals.push_back(iv);
					startSeg = -1;
				}
			}

			int offM = 0;
			int maybeM = 0;
			for (int s = 0; s < 48; s++)
			{
				if (offSegs[s]) offM += 30;
				else if (maybeSegs[s]) maybeM += 30;
			}
			gs.stats.offMinutes = offM;
			gs.stats.maybeMinutes = maybeM;
			gs.stats.onMinutes = 1440 - offM - maybeM;
			day.groupSchedules.push_back(gs);
		}

		data.days.push_back(day);
	}

	// Transitions per group
	const DaySchedule* todayDay = nullptr;
	const DaySchedule* tomorrowDay = nullptr;
	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (data.days[i].isToday && !todayDay)
		{
			todayDay = &data.days[i];
		}
		else if (data.days[i].isTomorrow && !tomorrowDay)
		{
			tomorrowDay = &data.days[i];
		}
	}
	if (!todayDay && !data.days.empty())
	{
		todayDay = &data.days[0];
	}
	if (!tomorrowDay && data.days.size() > 1 && &data.days[1] != todayDay)
	{
		tomorrowDay = &data.days[1];
	}

	if (todayDay)
	{
		for (size_t g = 0; g < todayDay->groupSchedules.size(); g++)
		{
			const GroupSchedule& tgs = todayDay->groupSchedules[g];
			std::vector<bool> tmSegs;
			if (tomorrowDay)
			{
				for (size_t k = 0; k < tomorrowDay->groupSchedules.size(); k++)
				{
					if (tomorrowDay->groupSchedules[k].groupKey == tgs.groupKey)
					{
						tmSegs = tomorrowDay->groupSchedules[k].offSegments;
						break;
					}
				}
			}
			TransitionInfo tr = computeTransitionFromSegments(tgs.offSegments, tmSegs, nowKyiv);
			data.transitionsByGroup[tgs.groupKey] = tr;
			if (g == 0)
			{
				data.nextTransition = tr;
			}
		}
	}

	// Current live outage banner
	if (hasHouseRecord)
	{
		data.currentOutage.reason = trim(jsonStr(houseRecord, "sub_type"));
		data.currentOutage.startDate = trim(jsonStr(houseRecord, "start_date"));
		data.currentOutage.endDate = trim(jsonStr(houseRecord, "end_date"));
		data.currentOutage.updateTimestamp = trim(jsonStr(ajaxObj, "updateTimestamp"));
		data.currentOutage.type = trim(jsonStr(houseRecord, "type"));
		data.currentOutage.isOutage = !data.currentOutage.reason.empty() || !data.currentOutage.startDate.empty() || !data.currentOutage.endDate.empty();
		data.currentOutage.source = "ajax";
	}
	else
	{
		data.currentOutage.isOutage = data.nextTransition.valid && data.nextTransition.schedulePowerOffNow;
		data.currentOutage.updateTimestamp = data.factUpdatedAt;
		data.currentOutage.source = "schedule";
	}

	std::string ajaxErr = jsonStr(root, "ajaxError");
	if (!ajaxErr.empty())
	{
		data.warnings.push_back("AJAX error: " + ajaxErr);
	}

	data.ok = !data.days.empty() || hasHouseRecord;
	return data;
}

std::vector<AlertEvent> ScheduleProcessor::findUpcomingOutageAlerts(const std::vector<DaySchedule>& days, int notifyMinutesBefore, const std::string& groupMode)
{
	std::vector<AlertEvent> out;
	if (days.empty())
	{
		return out;
	}
	int lead = notifyMinutesBefore < 1 ? 1 : notifyMinutesBefore;
	KyivDateTime now = getCurrentKyivDateTime();
	double nowMins = now.hour * 60.0 + now.minute + (now.second / 60.0);
	std::string filterMode = toLowerUtf8(trim(groupMode));

	const DaySchedule* todayDay = nullptr;
	const DaySchedule* tomorrowDay = nullptr;
	for (size_t i = 0; i < days.size(); i++)
	{
		if (days[i].isoDate == now.isoDate || days[i].isToday)
		{
			if (!todayDay) todayDay = &days[i];
		}
		else if (days[i].isTomorrow)
		{
			if (!tomorrowDay) tomorrowDay = &days[i];
		}
	}

	auto scanDay = [&](const DaySchedule* dayObj, double offsetMins, bool isTom)
	{
		if (!dayObj) return;
		for (size_t g = 0; g < dayObj->groupSchedules.size(); g++)
		{
			const GroupSchedule& gs = dayObj->groupSchedules[g];
			if (!filterMode.empty() && filterMode != "all" && !gs.groupKey.empty() && toLowerUtf8(gs.groupKey) != filterMode)
			{
				continue;
			}
			for (size_t i = 0; i < gs.outageIntervals.size(); i++)
			{
				const OutageInterval& iv = gs.outageIntervals[i];
				double minsUntil = (offsetMins + iv.startMinutes) - nowMins;
				if (minsUntil > 0.0 && minsUntil <= (double)lead)
				{
					AlertEvent ev;
					ev.isRestore = false;
					ev.eventKey = "off|" + gs.groupKey + "|" + dayObj->isoDate + "T" + iv.start;
					ev.groupKey = gs.groupKey;
					ev.groupLabel = gs.groupLabel;
					ev.timeStr = iv.start;
					ev.endTimeStr = iv.end;
					ev.minutesUntil = (int)std::ceil(minsUntil);
					ev.isTomorrow = isTom;
					out.push_back(ev);
				}
			}
		}
	};

	scanDay(todayDay, 0.0, false);
	scanDay(tomorrowDay, 1440.0, true);
	return out;
}

std::vector<AlertEvent> ScheduleProcessor::findUpcomingRestoreAlerts(const std::vector<DaySchedule>& days, int notifyMinutesBefore, const std::string& groupMode)
{
	std::vector<AlertEvent> out;
	if (days.empty())
	{
		return out;
	}
	int lead = notifyMinutesBefore < 0 ? 0 : (notifyMinutesBefore > 180 ? 180 : notifyMinutesBefore);
	KyivDateTime now = getCurrentKyivDateTime();
	double nowMins = now.hour * 60.0 + now.minute + (now.second / 60.0);
	std::string filterMode = toLowerUtf8(trim(groupMode));

	const DaySchedule* todayDay = nullptr;
	const DaySchedule* tomorrowDay = nullptr;
	for (size_t i = 0; i < days.size(); i++)
	{
		if (days[i].isoDate == now.isoDate || days[i].isToday)
		{
			if (!todayDay) todayDay = &days[i];
		}
		else if (days[i].isTomorrow)
		{
			if (!tomorrowDay) tomorrowDay = &days[i];
		}
	}

	auto continuesMidnight = [&](const std::string& gKey) -> bool
	{
		if (!tomorrowDay) return false;
		for (size_t g = 0; g < tomorrowDay->groupSchedules.size(); g++)
		{
			const GroupSchedule& tgs = tomorrowDay->groupSchedules[g];
			if (gKey.empty() || tgs.groupKey.empty() || toLowerUtf8(tgs.groupKey) == toLowerUtf8(gKey))
			{
				return !tgs.outageIntervals.empty() && tgs.outageIntervals[0].startMinutes == 0;
			}
		}
		return false;
	};

	auto scanDay = [&](const DaySchedule* dayObj, double offsetMins, bool isTom)
	{
		if (!dayObj) return;
		for (size_t g = 0; g < dayObj->groupSchedules.size(); g++)
		{
			const GroupSchedule& gs = dayObj->groupSchedules[g];
			if (!filterMode.empty() && filterMode != "all" && !gs.groupKey.empty() && toLowerUtf8(gs.groupKey) != filterMode)
			{
				continue;
			}
			for (size_t i = 0; i < gs.outageIntervals.size(); i++)
			{
				const OutageInterval& iv = gs.outageIntervals[i];
				if (!isTom && iv.endMinutes == 1440 && continuesMidnight(gs.groupKey))
				{
					continue;
				}
				double minsUntil = (offsetMins + iv.endMinutes) - nowMins;
				bool triggered = (lead == 0)
					? (minsUntil <= 0.0 && minsUntil > -2.0)
					: (minsUntil > 0.0 && minsUntil <= (double)lead);

				if (triggered)
				{
					AlertEvent ev;
					ev.isRestore = true;
					ev.eventKey = "on|" + gs.groupKey + "|" + dayObj->isoDate + "T" + iv.end;
					ev.groupKey = gs.groupKey;
					ev.groupLabel = gs.groupLabel;
					ev.timeStr = (iv.end == "24:00") ? "00:00" : iv.end;
					ev.minutesUntil = (lead == 0) ? 0 : (int)std::ceil(minsUntil);
					ev.isTomorrow = isTom || (iv.end == "24:00");
					out.push_back(ev);
				}
			}
		}
	};

	scanDay(todayDay, 0.0, false);
	scanDay(tomorrowDay, 1440.0, true);
	return out;
}

bool ScheduleProcessor::naturalCompareUk(const std::string& a, const std::string& b)
{
	size_t ia = 0;
	size_t ib = 0;
	std::string la = toLowerUtf8(a);
	std::string lb = toLowerUtf8(b);

	while (ia < la.size() && ib < lb.size())
	{
		bool da = (la[ia] >= '0' && la[ia] <= '9');
		bool db = (lb[ib] >= '0' && lb[ib] <= '9');
		if (da && db)
		{
			size_t sa = ia;
			while (ia < la.size() && la[ia] >= '0' && la[ia] <= '9') ia++;
			size_t sb = ib;
			while (ib < lb.size() && lb[ib] >= '0' && lb[ib] <= '9') ib++;

			// Strip leading zeros for numeric value comparison (no integer overflow)
			size_t za = sa;
			while (za < ia && la[za] == '0') za++;
			size_t zb = sb;
			while (zb < ib && lb[zb] == '0') zb++;

			size_t lenA = ia - za;
			size_t lenB = ib - zb;
			if (lenA != lenB)
			{
				return lenA < lenB;
			}
			for (size_t k = 0; k < lenA; k++)
			{
				if (la[za + k] != lb[zb + k])
				{
					return la[za + k] < lb[zb + k];
				}
			}
		}
		else
		{
			if (la[ia] != lb[ib])
			{
				return (unsigned char)la[ia] < (unsigned char)lb[ib];
			}
			ia++;
			ib++;
		}
	}
	return la.size() < lb.size();
}
