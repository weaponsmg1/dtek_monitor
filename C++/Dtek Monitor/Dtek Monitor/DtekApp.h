#pragma once

#include "windows.h"
#include "d3d9.h"
#include "Models.h"
#include "Translator.h"
#include "SettingsManager.h"
#include "SoundPlayer.h"
#include "TrayManager.h"
#include "DtekFetcher.h"
#include "UiRenderer.h"
#include "set"
#include "map"
#include "deque"
#include "string"

struct ScheduleBaseline
{
	bool hasBaseline = false;
	std::string todayDate;
	std::string todaySig;
	std::string tomorrowDate;
	std::string tomorrowSig;
};

struct PendingBalloon
{
	std::string title;
	std::string body;
	bool playSound = false;
	int alertKind = 0;
	std::string soundFile;
};

class DtekApp
{
public:
	static const UINT WM_BRING_TO_FRONT = WM_APP + 200;
	static const UINT_PTR TIMER_TICK_ID = 1001;

private:
	HINSTANCE hInstance;
	HWND hwnd;
	HICON appIcon;
	HANDLE singleInstanceMutex;

	LPDIRECT3D9 d3d9;
	LPDIRECT3DDEVICE9 d3dDevice;
	D3DPRESENT_PARAMETERS d3dpp;
	bool deviceLost;
	UINT pendingResizeW;
	UINT pendingResizeH;

	SettingsManager settingsMgr;
	Translator translator;
	SoundPlayer soundPlayer;
	TrayManager trayMgr;
	DtekFetcher fetcher;
	UiRenderer ui;
	UiCallbacks uiCallbacks;

	AppSettings settings;
	bool hasConfig;
	std::map<std::string, ScheduleData> schedulesById;
	std::map<std::string, std::string> rawJsonById;
	std::map<std::string, ScheduleBaseline> baselinesById;

	// Fetch queue: pairs of (addressId, forceReload)
	std::deque<std::pair<std::string, bool>> fetchQueue;
	std::string activeFetchAddrId;

	// Balloon notification queue to prevent simultaneous multi-street alerts from overwriting each other
	std::deque<PendingBalloon> balloonQueue;
	ULONGLONG lastBalloonShownTick;

	bool running;
	bool isHiddenInTray;
	bool hasShownTrayHint;
	bool isQuitting;

	ULONGLONG lastAutoRefreshTick;
	ULONGLONG lastNotifyCheckTick;
	ULONGLONG resumeRefreshAtTick;
	int resumeRetryCount;
	UINT taskbarCreatedMsg;
	float pendingRebuildScale;
	std::string lastKnownKyivDate;
	std::set<std::string> notifiedEventKeys;

	static LRESULT CALLBACK mainWndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
	bool createDeviceD3D();
	void cleanupDeviceD3D();
	void resetDevice();
	float getWindowDpiScale() const;
	float computeEffectiveScale(int scalePercent) const;
	void applyPendingScaleRebuild();

	const ScheduleData& getActiveSchedule() const;
	void enqueueAllAddressesRefresh(bool forceReload);
	void enqueueSingleAddressRefresh(const std::string& addrId, bool forceReload);
	void pumpFetchQueue();

	void queueBalloon(const std::string& title, const std::string& body, bool playSound, int alertKind, const std::string& soundFile);
	void pumpBalloonQueue();

	std::string buildDaySignature(const DaySchedule& day) const;
	std::string buildDayIntervalsSummary(const DaySchedule& day) const;
	void recordScheduleBaseline(const std::string& addrId, const ScheduleData& data);
	void checkScheduleChanges(const AddressProfile& profile, const ScheduleData& newData);

	void setupCallbacks();
	void showAndFocusWindow();
	void hideToTray();
	void handleSystemResume();
	void updateTrayTooltip();
	void checkNotifications();
	void checkPeriodicTasks();
	void sendTestNotification(int alertKind, const AddressProfile& previewAddr, const std::string& lang);
	void renderFrame();

public:
	DtekApp();
	~DtekApp();

	int run(HINSTANCE inst, bool startHiddenAutostart);
};
