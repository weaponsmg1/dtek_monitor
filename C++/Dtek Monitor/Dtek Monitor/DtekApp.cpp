#include "DtekApp.h"
#include "resource.h"
#include "vendor/imgui/imgui.h"
#include "vendor/imgui/imgui_impl_win32.h"
#include "vendor/imgui/imgui_impl_dx11.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

DtekApp::DtekApp()
{
	hInstance = nullptr;
	hwnd = nullptr;
	appIcon = nullptr;
	singleInstanceMutex = nullptr;
	d3dDevice = nullptr;
	d3dContext = nullptr;
	swapChain = nullptr;
	mainRenderTargetView = nullptr;
	hasConfig = false;
	running = true;
	isHiddenInTray = false;
	hasShownTrayHint = false;
	isQuitting = false;
	lastAutoRefreshTick = 0;
	lastNotifyCheckTick = 0;
	resumeRefreshAtTick = 0;
	resumeRetryCount = 0;
	taskbarCreatedMsg = 0;
}

DtekApp::~DtekApp()
{
	trayMgr.destroy();
	fetcher.shutdown();
	cleanupDeviceD3D();
	if (singleInstanceMutex)
	{
		CloseHandle(singleInstanceMutex);
		singleInstanceMutex = nullptr;
	}
}

bool DtekApp::createDeviceD3D()
{
	DXGI_SWAP_CHAIN_DESC sd = {};
	sd.BufferCount = 2;
	sd.BufferDesc.Width = 0;
	sd.BufferDesc.Height = 0;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = hwnd;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	UINT createFlags = 0;
	D3D_FEATURE_LEVEL featureLevel;
	const D3D_FEATURE_LEVEL levels[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

	HRESULT res = D3D11CreateDeviceAndSwapChain(
		nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createFlags,
		levels, 2, D3D11_SDK_VERSION,
		&sd, &swapChain, &d3dDevice, &featureLevel, &d3dContext
	);

	// Fallback to WARP software renderer on legacy Windows 7 GPUs without DX11 hardware
	if (res == DXGI_ERROR_UNSUPPORTED || FAILED(res))
	{
		res = D3D11CreateDeviceAndSwapChain(
			nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createFlags,
			levels, 2, D3D11_SDK_VERSION,
			&sd, &swapChain, &d3dDevice, &featureLevel, &d3dContext
		);
	}

	if (FAILED(res))
	{
		return false;
	}

	createRenderTarget();
	return true;
}

void DtekApp::createRenderTarget()
{
	ID3D11Texture2D* backBuf = nullptr;
	if (SUCCEEDED(swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuf))) && backBuf)
	{
		d3dDevice->CreateRenderTargetView(backBuf, nullptr, &mainRenderTargetView);
		backBuf->Release();
	}
}

void DtekApp::cleanupRenderTarget()
{
	if (mainRenderTargetView)
	{
		mainRenderTargetView->Release();
		mainRenderTargetView = nullptr;
	}
}

void DtekApp::cleanupDeviceD3D()
{
	cleanupRenderTarget();
	if (swapChain)
	{
		swapChain->Release();
		swapChain = nullptr;
	}
	if (d3dContext)
	{
		d3dContext->Release();
		d3dContext = nullptr;
	}
	if (d3dDevice)
	{
		d3dDevice->Release();
		d3dDevice = nullptr;
	}
}

bool DtekApp::recreateDeviceD3D()
{
	ImGui_ImplDX11_Shutdown();
	cleanupDeviceD3D();
	if (!createDeviceD3D())
	{
		return false;
	}
	ImGui_ImplDX11_Init(d3dDevice, d3dContext);
	return true;
}

float DtekApp::getWindowDpiScale() const
{
	typedef UINT(WINAPI* GetDpiForWindowFn)(HWND);
	HMODULE user32 = GetModuleHandleW(L"user32.dll");
	if (user32 && hwnd)
	{
		GetDpiForWindowFn getDpi = (GetDpiForWindowFn)GetProcAddress(user32, "GetDpiForWindow");
		if (getDpi)
		{
			UINT dpi = getDpi(hwnd);
			if (dpi >= 96 && dpi <= 384)
			{
				return (float)dpi / 96.0f;
			}
		}
	}
	HDC hdc = GetDC(hwnd);
	if (hdc)
	{
		int dpiX = GetDeviceCaps(hdc, LOGPIXELSX);
		ReleaseDC(hwnd, hdc);
		if (dpiX >= 96 && dpiX <= 384)
		{
			return (float)dpiX / 96.0f;
		}
	}
	return 1.0f;
}

void DtekApp::showAndFocusWindow()
{
	if (!hwnd)
	{
		return;
	}
	isHiddenInTray = false;
	if (IsIconic(hwnd))
	{
		ShowWindow(hwnd, SW_RESTORE);
	}
	else
	{
		ShowWindow(hwnd, SW_SHOW);
	}

	HWND fgWnd = GetForegroundWindow();
	DWORD fgThread = fgWnd ? GetWindowThreadProcessId(fgWnd, nullptr) : 0;
	DWORD curThread = GetCurrentThreadId();
	bool attached = false;
	if (fgThread != 0 && fgThread != curThread)
	{
		attached = (AttachThreadInput(fgThread, curThread, TRUE) != FALSE);
	}

	SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	BringWindowToTop(hwnd);
	SetForegroundWindow(hwnd);
	SetActiveWindow(hwnd);
	SetFocus(hwnd);

	if (attached)
	{
		AttachThreadInput(fgThread, curThread, FALSE);
	}
}

void DtekApp::handleSystemResume()
{
	// Reset potentially stalled WebView2/network state after Sleep/Hibernate
	fetcher.resetAfterResume();

	if (hwnd)
	{
		SetTimer(hwnd, TIMER_TICK_ID, 250, nullptr);
	}

	std::string curDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;
	if (!lastKnownKyivDate.empty() && curDate != lastKnownKyivDate)
	{
		lastKnownKyivDate = curDate;
		notifiedEventKeys.clear();
	}

	// Recompute live schedule transitions immediately for current wall-clock time
	if (!lastRawJson.empty() && hasConfig)
	{
		std::string prevDisp = scheduleData.fetchedAtDisplay;
		scheduleData = ScheduleProcessor::normalizeRawJson(lastRawJson, settings);
		scheduleData.fetchedAtDisplay = prevDisp;
		ui.onScheduleRefreshed(scheduleData);
		updateTrayTooltip();
	}

	// Schedule delayed fresh fetch (6s after wake so Wi-Fi/Ethernet can reconnect)
	if (hasConfig)
	{
		resumeRetryCount = 0;
		resumeRefreshAtTick = GetTickCount64() + 6000ULL;
	}
}

void DtekApp::hideToTray()
{
	if (!hwnd)
	{
		return;
	}
	isHiddenInTray = true;
	ShowWindow(hwnd, SW_HIDE);
	if (!hasShownTrayHint)
	{
		hasShownTrayHint = true;
		trayMgr.showBalloon(translator.get("trayBalloonTitle"), translator.get("trayBalloonBody"));
	}
}

void DtekApp::updateTrayTooltip()
{
	if (!scheduleData.ok)
	{
		trayMgr.setTooltip("DTEK Monitor");
		return;
	}
	std::string statusStr = scheduleData.currentOutage.isOutage
		? translator.get("trayPowerOff")
		: translator.get("trayPowerOn");
	std::string gText = ScheduleProcessor::formatGroupLabelForLang(scheduleData.groupKey, scheduleData.groupLabel, settings.language);
	trayMgr.setTooltip("DTEK Monitor - " + statusStr + " | " + gText);
}

void DtekApp::sendTestNotification(bool isRestore, const AppSettings& previewCfg)
{
	Translator tempTr;
	tempTr.setLanguage(previewCfg.language);

	std::string addr;
	if (!previewCfg.city.empty()) addr += previewCfg.city;
	if (!previewCfg.street.empty()) addr += (addr.empty() ? "" : ", ") + previewCfg.street;
	if (!previewCfg.house.empty()) addr += (addr.empty() ? "" : ", ") + previewCfg.house;
	if (addr.empty()) addr = tempTr.get("notifYourAddress");

	std::map<std::string, std::string> vars;
	vars["addr"] = addr;

	if (isRestore)
	{
		int mins = previewCfg.restoreNotifyMinutesBefore;
		vars["mins"] = std::to_string(mins);
		std::string body = (mins == 0)
			? tempTr.format("notifRestoreTestNowBody", vars)
			: tempTr.format("notifRestoreTestBody", vars);
		if (previewCfg.restoreNotifySoundEnabled)
		{
			soundPlayer.playAlert(true, previewCfg.restoreNotifySoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifRestoreTestTitle"), body);
	}
	else
	{
		vars["mins"] = std::to_string(previewCfg.notifyMinutesBefore);
		std::string body = tempTr.format("notifTestBody", vars);
		if (previewCfg.notifySoundEnabled)
		{
			soundPlayer.playAlert(false, previewCfg.notifySoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifTestTitle"), body);
	}
}

void DtekApp::checkNotifications()
{
	if (!hasConfig || !scheduleData.ok || scheduleData.days.empty())
	{
		return;
	}

	std::string addr;
	if (!settings.city.empty()) addr += settings.city;
	if (!settings.street.empty()) addr += (addr.empty() ? "" : ", ") + settings.street;
	if (!settings.house.empty()) addr += (addr.empty() ? "" : ", ") + settings.house;

	// 1. Pre-outage alerts
	if (settings.notificationsEnabled)
	{
		std::string mode = scheduleData.hasMultipleGroups ? settings.notifyGroupMode : "all";
		std::vector<AlertEvent> alerts = ScheduleProcessor::findUpcomingOutageAlerts(scheduleData.days, settings.notifyMinutesBefore, mode);
		for (size_t i = 0; i < alerts.size(); i++)
		{
			std::string key = settings.region + "|" + addr + "|" + alerts[i].eventKey + "|" + std::to_string(settings.notifyMinutesBefore);
			if (notifiedEventKeys.find(key) != notifiedEventKeys.end())
			{
				continue;
			}
			notifiedEventKeys.insert(key);

			std::string gKey = !alerts[i].groupKey.empty() ? alerts[i].groupKey : scheduleData.groupKey;
			std::string gLbl = !alerts[i].groupLabel.empty() ? alerts[i].groupLabel : scheduleData.groupLabel;
			std::string gTxt = ScheduleProcessor::formatGroupLabelForLang(gKey, gLbl, settings.language);

			std::map<std::string, std::string> vars;
			vars["mins"] = std::to_string(alerts[i].minutesUntil);
			vars["start"] = alerts[i].timeStr;
			vars["end"] = alerts[i].endTimeStr;
			vars["addr"] = addr;
			vars["group"] = gTxt.empty() ? "" : (" (" + gTxt + ")");

			if (settings.notifySoundEnabled)
			{
				soundPlayer.playAlert(false, settings.notifySoundFile);
			}
			trayMgr.showBalloon(translator.get("notifOutageTitle"), translator.format("notifOutageBody", vars));
		}
	}

	// 2. Power-ON (restoration) alerts
	if (settings.restoreNotificationsEnabled)
	{
		std::string mode = scheduleData.hasMultipleGroups ? settings.restoreNotifyGroupMode : "all";
		std::vector<AlertEvent> rAlerts = ScheduleProcessor::findUpcomingRestoreAlerts(scheduleData.days, settings.restoreNotifyMinutesBefore, mode);
		for (size_t i = 0; i < rAlerts.size(); i++)
		{
			std::string key = settings.region + "|" + addr + "|" + rAlerts[i].eventKey + "|" + std::to_string(settings.restoreNotifyMinutesBefore);
			if (notifiedEventKeys.find(key) != notifiedEventKeys.end())
			{
				continue;
			}
			notifiedEventKeys.insert(key);

			std::string gKey = !rAlerts[i].groupKey.empty() ? rAlerts[i].groupKey : scheduleData.groupKey;
			std::string gLbl = !rAlerts[i].groupLabel.empty() ? rAlerts[i].groupLabel : scheduleData.groupLabel;
			std::string gTxt = ScheduleProcessor::formatGroupLabelForLang(gKey, gLbl, settings.language);

			std::map<std::string, std::string> vars;
			vars["mins"] = std::to_string(rAlerts[i].minutesUntil);
			vars["time"] = rAlerts[i].timeStr;
			vars["addr"] = addr;
			vars["group"] = gTxt.empty() ? "" : (" (" + gTxt + ")");

			bool isNow = (rAlerts[i].minutesUntil == 0);
			const char* title = isNow ? translator.get("notifRestoreNowTitle") : translator.get("notifRestoreTitle");
			std::string body = translator.format(isNow ? "notifRestoreNowBody" : "notifRestoreBody", vars);

			if (settings.restoreNotifySoundEnabled)
			{
				soundPlayer.playAlert(true, settings.restoreNotifySoundFile);
			}
			trayMgr.showBalloon(title, body);
		}
	}

	if (notifiedEventKeys.size() > 80)
	{
		notifiedEventKeys.clear();
	}
}

void DtekApp::checkPeriodicTasks()
{
	fetcher.tick();

	ULONGLONG now = GetTickCount64();

	// Re-check notifications & live transitions every 20 seconds
	if (now - lastNotifyCheckTick >= 20000ULL)
	{
		lastNotifyCheckTick = now;
		if (!lastRawJson.empty() && hasConfig)
		{
			std::string prevDisp = scheduleData.fetchedAtDisplay;
			scheduleData = ScheduleProcessor::normalizeRawJson(lastRawJson, settings);
			scheduleData.fetchedAtDisplay = prevDisp;
		}
		checkNotifications();
	}

	// Delayed refresh after system wake from Sleep / Hibernate
	if (resumeRefreshAtTick > 0 && now >= resumeRefreshAtTick && hasConfig && !fetcher.isBusy() && !ui.isModalOpen())
	{
		resumeRefreshAtTick = 0;
		lastAutoRefreshTick = now;
		fetcher.requestSchedule(settings, true);
		return;
	}

	// Automatic midnight rollover OR periodic background refresh
	if (hasConfig && !fetcher.isBusy() && !ui.isModalOpen())
	{
		std::string curDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;
		bool midnightPassed = (!lastKnownKyivDate.empty() && curDate != lastKnownKyivDate);
		ULONGLONG intervalMs = (ULONGLONG)settings.refreshMinutes * 60ULL * 1000ULL;

		if (midnightPassed || (lastAutoRefreshTick > 0 && (now - lastAutoRefreshTick) >= intervalMs))
		{
			lastKnownKyivDate = curDate;
			lastAutoRefreshTick = now;
			fetcher.requestSchedule(settings, midnightPassed);
		}
	}
}

void DtekApp::setupCallbacks()
{
	fetcher.onStatus = [this](const std::string& stage, const std::string& msg)
	{
		ui.setSyncStatus(stage, msg);
	};

	fetcher.onScheduleDone = [this](bool ok, const std::string& rawJson, const std::string& err)
	{
		lastAutoRefreshTick = GetTickCount64();
		lastKnownKyivDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;
		if (ok && !rawJson.empty())
		{
			resumeRetryCount = 0;
			resumeRefreshAtTick = 0;
			lastRawJson = rawJson;
			scheduleData = ScheduleProcessor::normalizeRawJson(rawJson, settings);
			settingsMgr.saveScheduleCache(settings, rawJson);

			if (!scheduleData.groupKey.empty() && scheduleData.groupKey != settings.fallbackGroup)
			{
				settings.fallbackGroup = scheduleData.groupKey;
				settingsMgr.saveSettings(settings);
			}
			ui.onScheduleRefreshed(scheduleData);
			ui.setSyncStatus("ready", "");
			updateTrayTooltip();
			checkNotifications();
		}
		else if (!err.empty())
		{
			// After waking from sleep, Wi-Fi may still be reconnecting: retry up to 3 times
			if (resumeRetryCount < 3)
			{
				resumeRetryCount++;
				resumeRefreshAtTick = GetTickCount64() + 10000ULL;
			}
			ui.setSyncStatus("error", err);
		}
	};

	fetcher.onDirectoryDone = [this](bool ok, const AddressDirectory& dir, const std::string&)
	{
		if (ok && dir.loaded)
		{
			settingsMgr.saveDirectoryCache(dir);
		}
		ui.onDirectoryLoaded(dir.regionId, ok, dir);
	};

	fetcher.onHousesDone = [this](bool ok, const std::vector<std::string>& houses, const std::map<std::string, HouseGroupEntry>& groups, const std::string&)
	{
		ui.onHousesLoaded(ok, houses, groups, scheduleData);
	};

	uiCallbacks.onRefresh = [this](bool forceReload)
	{
		if (hasConfig)
		{
			fetcher.requestSchedule(settings, forceReload);
		}
	};

	uiCallbacks.onOpenSite = [this](const std::string& regionId)
	{
		fetcher.openLiveSite(regionId);
	};

	uiCallbacks.onSaveSettings = [this](const AppSettings& newCfg, bool addrChanged)
	{
		settings = newCfg;
		hasConfig = settings.isComplete();
		translator.setLanguage(settings.language);
		ui.applyTheme(settings.theme);
		settingsMgr.saveSettings(settings);
		ui.setConfigPathDisplay(settingsMgr.getConfigPathUtf8());
		notifiedEventKeys.clear();

		if (addrChanged)
		{
			scheduleData = ScheduleData();
			lastRawJson.clear();
		}
		if (hasConfig)
		{
			fetcher.requestSchedule(settings, addrChanged);
		}
	};

	uiCallbacks.onSwitchDisplayGroup = [this](const std::string& mode)
	{
		settings.displayGroupMode = mode;
		settingsMgr.saveSettings(settings);
		updateTrayTooltip();
	};

	uiCallbacks.onRequestDirectory = [this](const std::string& regionId, bool forceNetwork)
	{
		if (!forceNetwork)
		{
			AddressDirectory cached;
			if (settingsMgr.loadDirectoryCache(regionId, cached))
			{
				ui.onDirectoryLoaded(regionId, true, cached);
				return;
			}
		}
		fetcher.requestDirectory(regionId);
	};

	uiCallbacks.onRequestHouses = [this](const std::string& regionId, const std::string& city, const std::string& street)
	{
		fetcher.requestHouses(regionId, city, street);
	};

	uiCallbacks.onPickSoundFile = [this](const std::string& lang) -> std::string
	{
		return SoundPlayer::openSoundFileDialog(hwnd, lang);
	};

	uiCallbacks.onTestNotification = [this](bool isRestore, const AppSettings& previewCfg)
	{
		sendTestNotification(isRestore, previewCfg);
	};

	uiCallbacks.onModalOpenChanged = [this](bool opened)
	{
		fetcher.setKeepAlive(opened);
	};
}

LRESULT CALLBACK DtekApp::mainWndProc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp)
{
	if (ImGui::GetCurrentContext() != nullptr && ImGui_ImplWin32_WndProcHandler(hWnd, msg, wp, lp))
	{
		return true;
	}

	DtekApp* self = (DtekApp*)GetWindowLongPtrW(hWnd, GWLP_USERDATA);
	if (!self)
	{
		return DefWindowProcW(hWnd, msg, wp, lp);
	}

	if (self->taskbarCreatedMsg != 0 && msg == self->taskbarCreatedMsg)
	{
		self->trayMgr.destroy();
		self->trayMgr.init(hWnd, self->appIcon);
		self->updateTrayTooltip();
		return 0;
	}

	switch (msg)
	{
	case WM_POWERBROADCAST:
	{
		if (wp == PBT_APMRESUMEAUTOMATIC || wp == PBT_APMRESUMESUSPEND)
		{
			self->handleSystemResume();
		}
		return TRUE;
	}
	case WM_SIZE:
	{
		if (self->d3dDevice && wp != SIZE_MINIMIZED)
		{
			self->cleanupRenderTarget();
			self->swapChain->ResizeBuffers(0, (UINT)LOWORD(lp), (UINT)HIWORD(lp), DXGI_FORMAT_UNKNOWN, 0);
			self->createRenderTarget();
		}
		return 0;
	}
	case WM_GETMINMAXINFO:
	{
		MINMAXINFO* mmi = (MINMAXINFO*)lp;
		mmi->ptMinTrackSize.x = 840;
		mmi->ptMinTrackSize.y = 620;
		return 0;
	}
	case WM_CLOSE:
	{
		if (!self->isQuitting && self->hasConfig && self->settings.minimizeToTray)
		{
			self->hideToTray();
			return 0;
		}
		self->isQuitting = true;
		self->running = false;
		DestroyWindow(hWnd);
		return 0;
	}
	case WM_DESTROY:
	{
		self->running = false;
		PostQuitMessage(0);
		return 0;
	}
	case WM_TIMER:
	{
		if (wp == TIMER_TICK_ID)
		{
			self->checkPeriodicTasks();
		}
		return 0;
	}
	case WM_BRING_TO_FRONT:
	{
		self->showAndFocusWindow();
		return 0;
	}
	case TrayManager::WM_TRAYICON:
	{
		if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK)
		{
			self->showAndFocusWindow();
		}
		else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU)
		{
			self->trayMgr.showContextMenu(self->translator);
		}
		return 0;
	}
	case WM_COMMAND:
	{
		UINT cmd = LOWORD(wp);
		if (cmd == TrayManager::CMD_OPEN)
		{
			self->showAndFocusWindow();
		}
		else if (cmd == TrayManager::CMD_REFRESH)
		{
			if (self->hasConfig) self->fetcher.requestSchedule(self->settings, true);
		}
		else if (cmd == TrayManager::CMD_SETTINGS)
		{
			self->showAndFocusWindow();
			self->ui.openSettingsModal(self->settings, self->scheduleData, !self->hasConfig, self->uiCallbacks);
		}
		else if (cmd == TrayManager::CMD_EXIT)
		{
			self->isQuitting = true;
			self->running = false;
			DestroyWindow(hWnd);
		}
		return 0;
	}
	}

	return DefWindowProcW(hWnd, msg, wp, lp);
}

void DtekApp::renderFrame()
{
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	ui.render(settings, scheduleData, translator, fetcher.isBusy(), hasConfig, uiCallbacks);

	ImGui::Render();
	const ImVec4& bg = ui.getPalette().bgPage;
	const float clearColor[4] = { bg.x, bg.y, bg.z, 1.0f };
	d3dContext->OMSetRenderTargets(1, &mainRenderTargetView, nullptr);
	d3dContext->ClearRenderTargetView(mainRenderTargetView, clearColor);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	HRESULT hr = swapChain->Present(1, 0);
	if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
	{
		recreateDeviceD3D();
	}
	else if (hr == DXGI_STATUS_OCCLUDED)
	{
		Sleep(50);
	}
}

int DtekApp::run(HINSTANCE inst, bool startHiddenAutostart)
{
	hInstance = inst;

	// Single-instance check: focus existing instance if already running
	singleInstanceMutex = CreateMutexW(nullptr, TRUE, L"Local\\DtekMonitorCppSingleInstance");
	if (singleInstanceMutex && GetLastError() == ERROR_ALREADY_EXISTS)
	{
		HWND existing = FindWindowW(L"DtekMonitorMainWindowClass", nullptr);
		if (existing)
		{
			DWORD existingPid = 0;
			GetWindowThreadProcessId(existing, &existingPid);
			if (existingPid != 0)
			{
				AllowSetForegroundWindow(existingPid);
			}
			PostMessageW(existing, WM_BRING_TO_FRONT, 0, 0);
		}
		CloseHandle(singleInstanceMutex);
		singleInstanceMutex = nullptr;
		return 0;
	}

	taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");

	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	hasConfig = settingsMgr.loadSettings(settings);
	translator.setLanguage(settings.language);
	ui.setConfigPathDisplay(settingsMgr.getConfigPathUtf8());
	lastKnownKyivDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;

	appIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APP_ICON));
	if (!appIcon)
	{
		appIcon = LoadIconW(nullptr, IDI_APPLICATION);
	}

	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(wc);
	wc.style = CS_CLASSDC;
	wc.lpfnWndProc = mainWndProc;
	wc.hInstance = hInstance;
	wc.hIcon = appIcon;
	wc.hIconSm = appIcon;
	wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wc.lpszClassName = L"DtekMonitorMainWindowClass";
	RegisterClassExW(&wc);

	int winW = 1120;
	int winH = 820;
	int screenW = GetSystemMetrics(SM_CXSCREEN);
	int screenH = GetSystemMetrics(SM_CYSCREEN);
	int posX = (screenW - winW) / 2;
	int posY = (screenH - winH) / 2;
	if (posX < 20) posX = 20;
	if (posY < 20) posY = 20;

	hwnd = CreateWindowExW(
		0,
		wc.lpszClassName,
		L"DTEK Monitor",
		WS_OVERLAPPEDWINDOW,
		posX, posY, winW, winH,
		nullptr, nullptr, hInstance, nullptr
	);
	if (!hwnd)
	{
		CoUninitialize();
		return 1;
	}
	SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)this);

	if (!createDeviceD3D())
	{
		cleanupDeviceD3D();
		DestroyWindow(hwnd);
		CoUninitialize();
		return 1;
	}

	float dpiScale = getWindowDpiScale();
	if (dpiScale > 1.01f)
	{
		RECT workArea = {};
		SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
		int maxW = (int)((workArea.right - workArea.left) * 0.94f);
		int maxH = (int)((workArea.bottom - workArea.top) * 0.94f);
		int scaledW = (int)(1120.0f * dpiScale);
		int scaledH = (int)(820.0f * dpiScale);
		if (scaledW > maxW) scaledW = maxW;
		if (scaledH > maxH) scaledH = maxH;
		int newX = workArea.left + ((workArea.right - workArea.left) - scaledW) / 2;
		int newY = workArea.top + ((workArea.bottom - workArea.top) - scaledH) / 2;
		SetWindowPos(hwnd, nullptr, newX, newY, scaledW, scaledH, SWP_NOZORDER);
	}

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	ui.initFonts(io, dpiScale);
	ui.applyTheme(settings.theme);

	ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX11_Init(d3dDevice, d3dContext);

	trayMgr.init(hwnd, appIcon);
	fetcher.init(hInstance, settingsMgr.getWebViewUserDataDir());
	setupCallbacks();

	bool startHidden = startHiddenAutostart && hasConfig && settings.minimizeToTray;
	if (startHidden)
	{
		isHiddenInTray = true;
		ShowWindow(hwnd, SW_HIDE);
	}
	else
	{
		ShowWindow(hwnd, SW_SHOWDEFAULT);
		UpdateWindow(hwnd);
	}

	// Load cached schedule immediately while fresh fetch starts
	if (hasConfig)
	{
		if (settingsMgr.loadScheduleCache(settings, lastRawJson))
		{
			scheduleData = ScheduleProcessor::normalizeRawJson(lastRawJson, settings);
			ui.onScheduleRefreshed(scheduleData);
			updateTrayTooltip();
		}
		lastAutoRefreshTick = GetTickCount64();
		fetcher.requestSchedule(settings, false);
	}
	else
	{
		ui.openSettingsModal(settings, scheduleData, true, uiCallbacks);
	}

	SetTimer(hwnd, TIMER_TICK_ID, 250, nullptr);

	MSG msg = {};
	while (running)
	{
		if (isHiddenInTray)
		{
			// 0% CPU when hidden in tray: block until next Win32 message or 250ms timer!
			BOOL gm = GetMessageW(&msg, nullptr, 0, 0);
			if (gm <= 0)
			{
				break;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else
		{
			while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
			{
				TranslateMessage(&msg);
				DispatchMessageW(&msg);
				if (msg.message == WM_QUIT)
				{
					running = false;
				}
			}
			if (!running)
			{
				break;
			}
			renderFrame();
			if (IsIconic(hwnd))
			{
				Sleep(50);
			}
		}
	}

	KillTimer(hwnd, TIMER_TICK_ID);
	fetcher.shutdown();
	trayMgr.destroy();

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	cleanupDeviceD3D();
	UnregisterClassW(wc.lpszClassName, hInstance);
	CoUninitialize();
	return 0;
}
