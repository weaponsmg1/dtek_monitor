#pragma once

#include "string"
#include "vector"
#include "map"
#include "ctime"

class RegionInfo
{
public:
	std::string id;
	std::string nameUk;
	std::string operatorUk;
	std::string nameEn;
	std::string operatorEn;
	std::string siteUrl;
	bool hasCity;
	std::string fixedCity;
};

class GroupInfo
{
public:
	std::string groupKey;
	std::string groupLabel;
};

class AddressProfile
{
public:
	std::string id;
	std::string label;
	std::string region;
	std::string city;
	std::string street;
	std::string house;
	std::string fallbackGroup;
	std::string displayGroupMode;
	std::string notifyGroupMode;
	bool notificationsEnabled;
	int notifyMinutesBefore;
	bool notifySoundEnabled;
	std::string notifySoundFile;
	bool restoreNotificationsEnabled;
	int restoreNotifyMinutesBefore;
	bool restoreNotifySoundEnabled;
	std::string restoreNotifySoundFile;
	std::string restoreNotifyGroupMode;
	bool scheduleChangeNotifyEnabled;
	bool scheduleChangeSoundEnabled;
	std::string scheduleChangeSoundFile;

	AddressProfile();
	bool isComplete() const;
	std::string getDisplayName() const;
	std::string getFullAddress() const;
};

class AppSettings
{
public:
	std::vector<AddressProfile> addresses;
	int activeAddressIndex;

	int refreshMinutes;
	bool minimizeToTray;
	bool autoStart;
	std::string language;
	std::string theme;
	int uiScalePercent; // 0 = auto (system DPI), or 75..200

	AppSettings();
	bool isComplete() const;
	void ensureAtLeastOneAddress();
	AddressProfile& activeAddress();
	const AddressProfile& activeAddress() const;
	int findAddressIndexById(const std::string& id) const;
	std::string generateNextAddressId() const;
};

class HourSlot
{
public:
	int hourIndex;
	std::string key;
	std::string label;
	std::string startTime;
	std::string endTime;
	std::string state;
};

class OutageInterval
{
public:
	std::string start;
	std::string end;
	int startMinutes;
	int endMinutes;
	int durationMinutes;
};

class DayStats
{
public:
	int offMinutes;
	int maybeMinutes;
	int onMinutes;

	DayStats();
};

class TransitionInfo
{
public:
	bool valid;
	bool schedulePowerOffNow;
	std::string nextChangeTime;
	bool nextChangeIsTomorrow;
	int minutesUntilChange;
	std::string nextAction;
	std::string nextOutageTime;
	bool nextOutageIsTomorrow;
	int minutesUntilNextOutage;

	TransitionInfo();
};

class GroupSchedule
{
public:
	std::string groupKey;
	std::string groupLabel;
	bool hasGroupData;
	std::vector<HourSlot> slots;
	std::vector<OutageInterval> outageIntervals;
	DayStats stats;
	std::vector<bool> offSegments;
};

class DaySchedule
{
public:
	long long timestamp;
	std::string dateStr;
	std::string fullDateStr;
	std::string isoDate;
	bool isToday;
	bool isTomorrow;
	std::vector<GroupSchedule> groupSchedules;
};

class CurrentOutageInfo
{
public:
	bool isOutage;
	std::string reason;
	std::string startDate;
	std::string endDate;
	std::string updateTimestamp;
	std::string type;
	std::string source;

	CurrentOutageInfo();
};

class ScheduleData
{
public:
	bool ok;
	std::string fetchedAtDisplay;
	std::string regionId;
	std::string city;
	std::string street;
	std::string house;
	std::string groupKey;
	std::string groupLabel;
	std::vector<GroupInfo> groups;
	bool hasMultipleGroups;
	CurrentOutageInfo currentOutage;
	TransitionInfo nextTransition;
	std::map<std::string, TransitionInfo> transitionsByGroup;
	std::string factUpdatedAt;
	std::vector<DaySchedule> days;
	std::vector<std::string> warnings;

	ScheduleData();
};

class HouseGroupEntry
{
public:
	std::string groupKey;
	std::string groupLabel;
	std::vector<GroupInfo> groups;
};

class AddressDirectory
{
public:
	bool loaded;
	bool hasCity;
	std::string regionId;
	std::vector<std::string> cities;
	std::map<std::string, std::vector<std::string>> streetsByCity;

	AddressDirectory();
};

class AlertEvent
{
public:
	bool isRestore;
	std::string eventKey;
	std::string groupKey;
	std::string groupLabel;
	std::string timeStr;
	std::string endTimeStr;
	int minutesUntil;
	bool isTomorrow;
};

class KyivDateTime
{
public:
	int year;
	int month;
	int day;
	int hour;
	int minute;
	int second;
	std::string isoDate;
	std::string shortDate;
	std::string fullDate;
};

class ScheduleProcessor
{
public:
	static std::vector<RegionInfo> getRegions();
	static RegionInfo getRegionById(const std::string& regionId);

	static std::wstring utf8ToWide(const std::string& utf8);
	static std::string wideToUtf8(const std::wstring& wide);
	static std::string toLowerUtf8(const std::string& input);
	static std::string trim(const std::string& input);
	static std::string stripGeoPrefix(const std::string& lowerInput);
	static std::vector<std::string> filterSuggestions(const std::vector<std::string>& list, const std::string& query, size_t maxItems);

	static KyivDateTime getKyivDateTimeFromEpoch(long long epochSeconds);
	static KyivDateTime getCurrentKyivDateTime();
	static std::string formatLocalNowDisplay();
	static std::string pad2(int val);

	static GroupInfo normalizeGroupKey(const std::string& rawGroup, const std::map<std::string, std::string>& schNames);
	static std::vector<GroupInfo> normalizeGroupList(const std::vector<std::string>& rawGroups, const std::map<std::string, std::string>& schNames);
	static std::string formatGroupLabelForLang(const std::string& groupKey, const std::string& groupLabel, const std::string& lang);

	static ScheduleData normalizeRawJson(const std::string& rawJsonText, const AddressProfile& profile);
	static TransitionInfo computeTransitionFromSegments(const std::vector<bool>& todayOff, const std::vector<bool>& tomorrowOff, const KyivDateTime& nowKyiv);
	static std::vector<AlertEvent> findUpcomingOutageAlerts(const std::vector<DaySchedule>& days, int notifyMinutesBefore, const std::string& groupMode);
	static std::vector<AlertEvent> findUpcomingRestoreAlerts(const std::vector<DaySchedule>& days, int notifyMinutesBefore, const std::string& groupMode);
	static bool naturalCompareUk(const std::string& a, const std::string& b);
};
