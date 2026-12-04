#pragma once

#include "Models.h"
#include "Translator.h"
#include "vendor/imgui/imgui.h"
#include "string"
#include "vector"
#include "map"
#include "functional"

class ThemePalette
{
public:
	ImVec4 bgPage;
	ImVec4 bgCard;
	ImVec4 bgSubtle;
	ImVec4 bgElevated;
	ImVec4 bgHover;
	ImVec4 textMain;
	ImVec4 textSecondary;
	ImVec4 textMuted;
	ImVec4 border;
	ImVec4 yellow;
	ImVec4 yellowHover;
	ImVec4 outageBg;
	ImVec4 outageBorder;
	ImVec4 outageText;
	ImVec4 okBg;
	ImVec4 okBorder;
	ImVec4 okText;
	ImVec4 slotOff;
	ImVec4 slotOn;
	ImVec4 slotMaybe;
	ImVec4 slotIcon;
	ImVec4 currentHour;
	ImVec4 currentHourBg;
	ImVec4 syncBg;
	ImVec4 syncBorder;
	ImVec4 syncText;
	ImVec4 errorBg;
	ImVec4 errorBorder;
	ImVec4 errorText;
	ImVec4 pillBg;
	ImVec4 pillBorder;
	ImVec4 pillText;
	ImVec4 pillOffBg;
	ImVec4 pillOffBorder;
	ImVec4 pillOffText;
};

class UiCallbacks
{
public:
	std::function<void(bool)> onRefresh;
	std::function<void(const std::string&)> onOpenSite;
	std::function<void(const AppSettings&, bool)> onSaveSettings;
	std::function<void(const std::string&)> onSwitchDisplayGroup;
	std::function<void(const std::string&, bool)> onRequestDirectory;
	std::function<void(const std::string&, const std::string&, const std::string&)> onRequestHouses;
	std::function<std::string(const std::string&)> onPickSoundFile;
	std::function<void(int, const AppSettings&)> onTestNotification;
	std::function<void(bool)> onModalOpenChanged;
	std::function<void(int)> onUiScalePreview;
};

class UiRenderer
{
private:
	ImFont* fontRegular;
	ImFont* fontBold;
	ImFont* fontSmall;
	ImFont* fontTitle;
	ImFont* fontGrid;
	float uiScale;
	std::string currentThemeName;
	ThemePalette palette;

	bool modalOpen;
	bool modalRequiredFirstRun;
	int modalTab; // 0 = settings, 1 = about
	AppSettings editCfg;
	std::string originalLang;
	std::string originalTheme;
	int originalScalePercent;

	char cityBuf[256];
	char streetBuf[256];
	char houseBuf[128];

	bool cityDropdownOpen;
	bool streetDropdownOpen;
	bool houseDropdownOpen;

	std::string dirStatusState; // loading, ready, error
	std::string dirStatusRegion;
	std::map<std::string, AddressDirectory> dirCache;

	bool housesLoading;
	std::string housesLoadedKey;
	std::vector<std::string> housesList;
	std::map<std::string, HouseGroupEntry> housesGroups;
	std::vector<GroupInfo> detectedGroups;

	int selectedDayIndex;
	std::string syncStage;
	std::string syncMessage;
	std::string configPathDisplay;

	unsigned long long testOutageFeedbackUntil;
	unsigned long long testRestoreFeedbackUntil;
	unsigned long long testChangeFeedbackUntil;

	float sc(float v) const;
	void drawLightningBolt(ImDrawList* dl, ImVec2 center, float size, ImU32 color) const;
	void drawSlotIcon(ImDrawList* dl, ImVec2 center, float size, const std::string& state) const;
	void drawLogoBadge(ImDrawList* dl, ImVec2 pos, float size) const;
	std::string getActiveDisplayMode(const ScheduleData& data, const AppSettings& cfg) const;
	std::vector<GroupSchedule> getVisibleGroupSchedules(const ScheduleData& data, const AppSettings& cfg, const DaySchedule& day) const;
	TransitionInfo getEffectiveTransition(const ScheduleData& data, const AppSettings& cfg) const;
	void updateDetectedGroupsFromHouse(const ScheduleData& data);
	void triggerHousesIfReady(const UiCallbacks& cb);
	void renderTopBar(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb);
	void renderAddressBar(const AppSettings& cfg, const ScheduleData& data, const Translator& tr);
	void renderStatusCard(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, bool hasConfig);
	void renderScheduleCard(const AppSettings& cfg, const ScheduleData& data, const Translator& tr, const UiCallbacks& cb);
	void renderFooter(const AppSettings& cfg, const ScheduleData& data, const Translator& tr);
	void renderSettingsModal(const AppSettings& savedCfg, const ScheduleData& data, Translator& tr, const UiCallbacks& cb);

public:
	UiRenderer();

	void initFonts(ImGuiIO& io, float dpiScale = 1.0f);
	void applyTheme(const std::string& themeName);
	void reapplyCurrentTheme();
	const ThemePalette& getPalette() const;

	void setConfigPathDisplay(const std::string& pathUtf8);
	void setSyncStatus(const std::string& stage, const std::string& message);
	void onDirectoryLoaded(const std::string& regionId, bool ok, const AddressDirectory& dir);
	void onHousesLoaded(bool ok, const std::vector<std::string>& houses, const std::map<std::string, HouseGroupEntry>& groups, const ScheduleData& currentData);
	void onScheduleRefreshed(const ScheduleData& data);

	void openSettingsModal(const AppSettings& currentCfg, const ScheduleData& data, bool requiredFirstRun, const UiCallbacks& cb);
	bool isModalOpen() const;

	void render(const AppSettings& cfg, const ScheduleData& data, Translator& tr, bool isBusy, bool hasConfig, const UiCallbacks& cb);
};
