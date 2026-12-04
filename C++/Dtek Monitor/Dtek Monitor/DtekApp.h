#pragma once

#include "windows.h"
#include "d3d11.h"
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

	ID3D11Device* d3dDevice;
	ID3D11DeviceContext* d3dContext;
	IDXGISwapChain* swapChain;
	ID3D11RenderTargetView* mainRenderTargetView;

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
	std::string lastKnownKyivDate;
	std::set<std::string> notifiedEventKeys;

	static LRESULT CALLBACK mainWndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
	bool createDeviceD3D();
	bool recreateDeviceD3D();
	void cleanupDeviceD3D();
	void createRenderTarget();
	void cleanupRenderTarget();
	float getWindowDpiScale() const;

	void setupCallbacks();
	void showAndFocusWindow();
	void hideToTray();
	void handleSystemResume();
	void updateTrayTooltip();
	void checkNotifications();
	void checkPeriodicTasks();
	void sendTestNotification(bool isRestore, const AppSettings& previewCfg);
	void renderFrame();

public:
	DtekApp();
	~DtekApp();

	int run(HINSTANCE inst, bool startHiddenAutostart);
};
