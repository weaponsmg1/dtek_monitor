#include "DtekApp.h"
#include "resource.h"
#include "vendor/imgui/imgui.h"
#include "vendor/imgui/imgui_impl_win32.h"
#include "vendor/imgui/imgui_impl_dx9.h"
#include "cstring"
#include "vector"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

DtekApp::DtekApp()
{
	hInstance = nullptr;
	hwnd = nullptr;
	appIcon = nullptr;
	singleInstanceMutex = nullptr;
	d3d9 = nullptr;
	d3dDevice = nullptr;
	std::memset(&d3dpp, 0, sizeof(d3dpp));
	deviceLost = false;
	pendingResizeW = 0;
	pendingResizeH = 0;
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
	pendingRebuildScale = 0.0f;
	hasScheduleBaseline = false;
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
	d3d9 = Direct3DCreate9(D3D_SDK_VERSION);
	if (!d3d9)
	{
		return false;
	}

	std::memset(&d3dpp, 0, sizeof(d3dpp));
	d3dpp.Windowed = TRUE;
	d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp.BackBufferFormat = D3DFMT_X8R8G8B8;
	d3dpp.EnableAutoDepthStencil = TRUE;
	d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
	d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

	HRESULT hr = d3d9->CreateDevice(
		D3DADAPTER_DEFAULT,
		D3DDEVTYPE_HAL,
		hwnd,
		D3DCREATE_HARDWARE_VERTEXPROCESSING,
		&d3dpp,
		&d3dDevice
	);
	if (FAILED(hr))
	{
		hr = d3d9->CreateDevice(
			D3DADAPTER_DEFAULT,
			D3DDEVTYPE_HAL,
			hwnd,
			D3DCREATE_SOFTWARE_VERTEXPROCESSING,
			&d3dpp,
			&d3dDevice
		);
	}
	if (FAILED(hr))
	{
		return false;
	}
	deviceLost = false;
	return true;
}

void DtekApp::cleanupDeviceD3D()
{
	if (d3dDevice)
	{
		d3dDevice->Release();
		d3dDevice = nullptr;
	}
	if (d3d9)
	{
		d3d9->Release();
		d3d9 = nullptr;
	}
}

void DtekApp::resetDevice()
{
	if (!d3dDevice)
	{
		return;
	}
	ImGui_ImplDX9_InvalidateDeviceObjects();
	HRESULT hr = d3dDevice->Reset(&d3dpp);
	if (hr == D3DERR_INVALIDCALL)
	{
		return;
	}
	if (SUCCEEDED(hr))
	{
		ImGui_ImplDX9_CreateDeviceObjects();
		deviceLost = false;
	}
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

float DtekApp::computeEffectiveScale(int scalePercent) const
{
	if (scalePercent >= 75 && scalePercent <= 200)
	{
		return (float)scalePercent / 100.0f;
	}
	return getWindowDpiScale();
}

void DtekApp::applyPendingScaleRebuild()
{
	if (pendingRebuildScale <= 0.0f)
	{
		return;
	}
	float newScale = pendingRebuildScale;
	pendingRebuildScale = 0.0f;

	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Clear();
	ui.initFonts(io, newScale);
	ImGui_ImplDX9_InvalidateDeviceObjects();
	ImGui_ImplDX9_CreateDeviceObjects();
	ui.reapplyCurrentTheme();
}

std::string DtekApp::buildDaySignature(const DaySchedule& day) const
{
	std::string sig;
	for (size_t g = 0; g < day.groupSchedules.size(); g++)
	{
		const GroupSchedule& gs = day.groupSchedules[g];
		sig += gs.groupKey + ":";
		for (size_t h = 0; h < gs.slots.size(); h++)
		{
			sig += gs.slots[h].state + ",";
		}
		sig += ";";
	}
	return sig;
}

std::string DtekApp::buildDayIntervalsSummary(const DaySchedule& day) const
{
	std::string out;
	bool multi = (day.groupSchedules.size() > 1);
	for (size_t g = 0; g < day.groupSchedules.size(); g++)
	{
		const GroupSchedule& gs = day.groupSchedules[g];
		if (g > 0) out += "; ";
		if (multi)
		{
			std::string shortG = gs.groupKey;
			if (shortG.rfind("GPV", 0) == 0) shortG = shortG.substr(3);
			out += "[" + shortG + "] ";
		}
		if (gs.outageIntervals.empty())
		{
			out += translator.get("notifChangeNoOutages");
		}
		else
		{
			for (size_t k = 0; k < gs.outageIntervals.size(); k++)
			{
				if (k > 0) out += ", ";
				out += gs.outageIntervals[k].start + "-" + gs.outageIntervals[k].end;
			}
		}
	}
	return out.empty() ? std::string(translator.get("notifChangeNoOutages")) : out;
}

void DtekApp::recordScheduleBaseline(const ScheduleData& data)
{
	baselineTodayDate.clear();
	baselineTodaySig.clear();
	baselineTomorrowDate.clear();
	baselineTomorrowSig.clear();

	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (data.days[i].isToday)
		{
			baselineTodayDate = data.days[i].isoDate;
			baselineTodaySig = buildDaySignature(data.days[i]);
		}
		else if (data.days[i].isTomorrow)
		{
			baselineTomorrowDate = data.days[i].isoDate;
			baselineTomorrowSig = buildDaySignature(data.days[i]);
		}
	}
	hasScheduleBaseline = !baselineTodayDate.empty();
}

void DtekApp::checkScheduleChanges(const ScheduleData& newData)
{
	if (!newData.ok || newData.days.empty())
	{
		return;
	}
	if (!hasScheduleBaseline)
	{
		recordScheduleBaseline(newData);
		return;
	}

	const DaySchedule* curToday = nullptr;
	const DaySchedule* curTomorrow = nullptr;
	for (size_t i = 0; i < newData.days.size(); i++)
	{
		if (newData.days[i].isToday) curToday = &newData.days[i];
		else if (newData.days[i].isTomorrow) curTomorrow = &newData.days[i];
	}

	bool todayChanged = false;
	bool tomorrowNew = false;
	bool tomorrowChanged = false;

	if (curToday)
	{
		std::string newTodaySig = buildDaySignature(*curToday);
		if (curToday->isoDate == baselineTodayDate)
		{
			if (newTodaySig != baselineTodaySig)
			{
				todayChanged = true;
			}
		}
		else if (curToday->isoDate == baselineTomorrowDate && !baselineTomorrowSig.empty())
		{
			// Midnight rolled over: compare new today against yesterday's known tomorrow
			if (newTodaySig != baselineTomorrowSig)
			{
				todayChanged = true;
			}
		}
	}

	if (curTomorrow)
	{
		std::string newTomSig = buildDaySignature(*curTomorrow);
		if (curTomorrow->isoDate == baselineTomorrowDate)
		{
			if (!baselineTomorrowSig.empty() && newTomSig != baselineTomorrowSig)
			{
				tomorrowChanged = true;
			}
		}
		else if (!newTomSig.empty())
		{
			tomorrowNew = true;
		}
	}

	recordScheduleBaseline(newData);

	if (!settings.scheduleChangeNotifyEnabled)
	{
		return;
	}

	std::string addr;
	if (!settings.city.empty()) addr += settings.city;
	if (!settings.street.empty()) addr += (addr.empty() ? "" : ", ") + settings.street;
	if (!settings.house.empty()) addr += (addr.empty() ? "" : ", ") + settings.house;
	if (addr.empty()) addr = translator.get("notifYourAddress");

	if (todayChanged && curToday)
	{
		std::map<std::string, std::string> vars;
		vars["addr"] = addr;
		vars["intervals"] = buildDayIntervalsSummary(*curToday);
		if (settings.scheduleChangeSoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_SCHEDULE_CHANGE, settings.scheduleChangeSoundFile);
		}
		trayMgr.showBalloon(translator.get("notifChangeTodayTitle"), translator.format("notifChangeTodayBody", vars));
	}
	else if ((tomorrowNew || tomorrowChanged) && curTomorrow)
	{
		std::map<std::string, std::string> vars;
		vars["addr"] = addr;
		vars["intervals"] = buildDayIntervalsSummary(*curTomorrow);
		if (settings.scheduleChangeSoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_SCHEDULE_CHANGE, settings.scheduleChangeSoundFile);
		}
		const char* bodyKey = tomorrowNew ? "notifChangeTomorrowNewBody" : "notifChangeTomorrowUpdatedBody";
		trayMgr.showBalloon(translator.get("notifChangeTomorrowTitle"), translator.format(bodyKey, vars));
	}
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

void DtekApp::sendTestNotification(int alertKind, const AppSettings& previewCfg)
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

	if (alertKind == SoundPlayer::ALERT_RESTORE)
	{
		int mins = previewCfg.restoreNotifyMinutesBefore;
		vars["mins"] = std::to_string(mins);
		std::string body = (mins == 0)
			? tempTr.format("notifRestoreTestNowBody", vars)
			: tempTr.format("notifRestoreTestBody", vars);
		if (previewCfg.restoreNotifySoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_RESTORE, previewCfg.restoreNotifySoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifRestoreTestTitle"), body);
	}
	else if (alertKind == SoundPlayer::ALERT_SCHEDULE_CHANGE)
	{
		std::string body = tempTr.format("notifChangeTestBody", vars);
		if (previewCfg.scheduleChangeSoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_SCHEDULE_CHANGE, previewCfg.scheduleChangeSoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifChangeTodayTitle"), body);
	}
	else
	{
		vars["mins"] = std::to_string(previewCfg.notifyMinutesBefore);
		std::string body = tempTr.format("notifTestBody", vars);
		if (previewCfg.notifySoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_OUTAGE, previewCfg.notifySoundFile);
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
			checkScheduleChanges(scheduleData);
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
		int prevScale = settings.uiScalePercent;
		settings = newCfg;
		hasConfig = settings.isComplete();
		translator.setLanguage(settings.language);
		ui.applyTheme(settings.theme);
		if (settings.uiScalePercent != prevScale)
		{
			pendingRebuildScale = computeEffectiveScale(settings.uiScalePercent);
		}
		settingsMgr.saveSettings(settings);
		ui.setConfigPathDisplay(settingsMgr.getConfigPathUtf8());
		notifiedEventKeys.clear();

		if (addrChanged)
		{
			scheduleData = ScheduleData();
			lastRawJson.clear();
			hasScheduleBaseline = false;
			baselineTodayDate.clear();
			baselineTodaySig.clear();
			baselineTomorrowDate.clear();
			baselineTomorrowSig.clear();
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

	uiCallbacks.onTestNotification = [this](int alertKind, const AppSettings& previewCfg)
	{
		sendTestNotification(alertKind, previewCfg);
	};

	uiCallbacks.onModalOpenChanged = [this](bool opened)
	{
		fetcher.setKeepAlive(opened);
	};

	uiCallbacks.onUiScalePreview = [this](int scalePercent)
	{
		pendingRebuildScale = computeEffectiveScale(scalePercent);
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
	case 0x02E0: // WM_DPICHANGED
	{
		if (self->settings.uiScalePercent == 0)
		{
			UINT newDpi = HIWORD(wp);
			if (newDpi >= 96 && newDpi <= 384)
			{
				self->pendingRebuildScale = (float)newDpi / 96.0f;
			}
		}
		RECT* suggested = (RECT*)lp;
		if (suggested)
		{
			SetWindowPos(
				hWnd, nullptr,
				suggested->left, suggested->top,
				suggested->right - suggested->left,
				suggested->bottom - suggested->top,
				SWP_NOZORDER | SWP_NOACTIVATE
			);
		}
		return 0;
	}
	case WM_SIZE:
	{
		if (wp != SIZE_MINIMIZED)
		{
			self->pendingResizeW = (UINT)LOWORD(lp);
			self->pendingResizeH = (UINT)HIWORD(lp);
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
	if (!d3dDevice)
	{
		return;
	}
	if (deviceLost)
	{
		HRESULT hr = d3dDevice->TestCooperativeLevel();
		if (hr == D3DERR_DEVICELOST)
		{
			Sleep(50);
			return;
		}
		if (hr == D3DERR_DEVICENOTRESET)
		{
			resetDevice();
		}
		if (deviceLost)
		{
			return;
		}
	}
	if (pendingResizeW != 0 && pendingResizeH != 0)
	{
		d3dpp.BackBufferWidth = pendingResizeW;
		d3dpp.BackBufferHeight = pendingResizeH;
		pendingResizeW = 0;
		pendingResizeH = 0;
		resetDevice();
	}
	if (pendingRebuildScale > 0.0f)
	{
		applyPendingScaleRebuild();
	}

	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	ui.render(settings, scheduleData, translator, fetcher.isBusy(), hasConfig, uiCallbacks);

	ImGui::EndFrame();
	d3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
	d3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	d3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);

	const ImVec4& bg = ui.getPalette().bgPage;
	D3DCOLOR clearCol = D3DCOLOR_RGBA(
		(int)(bg.x * 255.0f),
		(int)(bg.y * 255.0f),
		(int)(bg.z * 255.0f),
		255
	);
	d3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clearCol, 1.0f, 0);
	if (d3dDevice->BeginScene() >= 0)
	{
		ImGui::Render();
		ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
		d3dDevice->EndScene();
	}
	HRESULT result = d3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
	if (result == D3DERR_DEVICELOST)
	{
		deviceLost = true;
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

	float dpiScale = computeEffectiveScale(settings.uiScalePercent);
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
	ImGui_ImplDX9_Init(d3dDevice);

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
			recordScheduleBaseline(scheduleData);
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

	ImGui_ImplDX9_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	cleanupDeviceD3D();
	UnregisterClassW(wc.lpszClassName, hInstance);
	CoUninitialize();
	return 0;
}
