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
#include "string"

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
	ScheduleData scheduleData;
	std::string lastRawJson;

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

	// Schedule change tracking (avoids false alerts on first load / midnight rollover)
	bool hasScheduleBaseline;
	std::string baselineTodayDate;
	std::string baselineTodaySig;
	std::string baselineTomorrowDate;
	std::string baselineTomorrowSig;

	static LRESULT CALLBACK mainWndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
	bool createDeviceD3D();
	void cleanupDeviceD3D();
	void resetDevice();
	float getWindowDpiScale() const;
	float computeEffectiveScale(int scalePercent) const;
	void applyPendingScaleRebuild();

	std::string buildDaySignature(const DaySchedule& day) const;
	std::string buildDayIntervalsSummary(const DaySchedule& day) const;
	void recordScheduleBaseline(const ScheduleData& data);
	void checkScheduleChanges(const ScheduleData& newData);

	void setupCallbacks();
	void showAndFocusWindow();
	void hideToTray();
	void handleSystemResume();
	void updateTrayTooltip();
	void checkNotifications();
	void checkPeriodicTasks();
	void sendTestNotification(int alertKind, const AppSettings& previewCfg);
	void renderFrame();

public:
	DtekApp();
	~DtekApp();

	int run(HINSTANCE inst, bool startHiddenAutostart);
};
