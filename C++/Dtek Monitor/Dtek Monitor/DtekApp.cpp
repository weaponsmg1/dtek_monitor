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
	lastBalloonShownTick = 0;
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

const ScheduleData& DtekApp::getActiveSchedule() const
{
	static ScheduleData emptyData;
	const AddressProfile& active = settings.activeAddress();
	auto it = schedulesById.find(active.id);
	if (it != schedulesById.end())
	{
		return it->second;
	}
	return emptyData;
}

void DtekApp::enqueueAllAddressesRefresh(bool forceReload)
{
	fetchQueue.clear();
	if (settings.addresses.empty())
	{
		return;
	}
	int activeIdx = settings.activeAddressIndex;
	if (activeIdx < 0 || activeIdx >= (int)settings.addresses.size())
	{
		activeIdx = 0;
	}

	// Active address goes first so UI updates immediately
	if (settings.addresses[(size_t)activeIdx].isComplete())
	{
		fetchQueue.push_back(std::make_pair(settings.addresses[(size_t)activeIdx].id, forceReload));
	}
	for (size_t i = 0; i < settings.addresses.size(); i++)
	{
		if ((int)i == activeIdx) continue;
		if (settings.addresses[i].isComplete())
		{
			// For same region, subsequent streets don't need forceReload if first already reloaded
			bool subForce = forceReload && (settings.addresses[i].region != settings.addresses[(size_t)activeIdx].region);
			fetchQueue.push_back(std::make_pair(settings.addresses[i].id, subForce));
		}
	}
	pumpFetchQueue();
}

void DtekApp::enqueueSingleAddressRefresh(const std::string& addrId, bool forceReload)
{
	for (size_t i = 0; i < fetchQueue.size(); i++)
	{
		if (fetchQueue[i].first == addrId)
		{
			if (forceReload) fetchQueue[i].second = true;
			pumpFetchQueue();
			return;
		}
	}
	fetchQueue.push_front(std::make_pair(addrId, forceReload));
	pumpFetchQueue();
}

void DtekApp::pumpFetchQueue()
{
	if (fetcher.isBusy() || ui.isModalOpen() || fetchQueue.empty())
	{
		return;
	}
	while (!fetchQueue.empty())
	{
		std::pair<std::string, bool> item = fetchQueue.front();
		fetchQueue.pop_front();
		int idx = settings.findAddressIndexById(item.first);
		if (idx >= 0 && settings.addresses[(size_t)idx].isComplete())
		{
			activeFetchAddrId = item.first;
			fetcher.requestSchedule(settings.addresses[(size_t)idx], item.second);
			return;
		}
	}
}

void DtekApp::queueBalloon(const std::string& title, const std::string& body, bool playSound, int alertKind, const std::string& soundFile)
{
	PendingBalloon b;
	b.title = title;
	b.body = body;
	b.playSound = playSound;
	b.alertKind = alertKind;
	b.soundFile = soundFile;
	balloonQueue.push_back(b);
	pumpBalloonQueue();
}

void DtekApp::pumpBalloonQueue()
{
	if (balloonQueue.empty())
	{
		return;
	}
	ULONGLONG now = GetTickCount64();
	if (lastBalloonShownTick > 0 && (now - lastBalloonShownTick) < 3500ULL)
	{
		return;
	}
	PendingBalloon b = balloonQueue.front();
	balloonQueue.pop_front();
	lastBalloonShownTick = now;

	if (b.playSound)
	{
		soundPlayer.playAlertKind(b.alertKind, b.soundFile);
	}
	trayMgr.showBalloon(b.title, b.body);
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

void DtekApp::recordScheduleBaseline(const std::string& addrId, const ScheduleData& data)
{
	ScheduleBaseline& bl = baselinesById[addrId];
	bl.todayDate.clear();
	bl.todaySig.clear();
	bl.tomorrowDate.clear();
	bl.tomorrowSig.clear();

	for (size_t i = 0; i < data.days.size(); i++)
	{
		if (data.days[i].isToday)
		{
			bl.todayDate = data.days[i].isoDate;
			bl.todaySig = buildDaySignature(data.days[i]);
		}
		else if (data.days[i].isTomorrow)
		{
			bl.tomorrowDate = data.days[i].isoDate;
			bl.tomorrowSig = buildDaySignature(data.days[i]);
		}
	}
	bl.hasBaseline = !bl.todayDate.empty();
}

void DtekApp::checkScheduleChanges(const AddressProfile& profile, const ScheduleData& newData)
{
	if (!newData.ok || newData.days.empty())
	{
		return;
	}
	ScheduleBaseline& bl = baselinesById[profile.id];
	if (!bl.hasBaseline)
	{
		recordScheduleBaseline(profile.id, newData);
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
		if (curToday->isoDate == bl.todayDate)
		{
			if (newTodaySig != bl.todaySig)
			{
				todayChanged = true;
			}
		}
		else if (curToday->isoDate == bl.tomorrowDate && !bl.tomorrowSig.empty())
		{
			if (newTodaySig != bl.tomorrowSig)
			{
				todayChanged = true;
			}
		}
	}

	if (curTomorrow)
	{
		std::string newTomSig = buildDaySignature(*curTomorrow);
		if (curTomorrow->isoDate == bl.tomorrowDate)
		{
			if (!bl.tomorrowSig.empty() && newTomSig != bl.tomorrowSig)
			{
				tomorrowChanged = true;
			}
		}
		else if (!newTomSig.empty())
		{
			tomorrowNew = true;
		}
	}

	recordScheduleBaseline(profile.id, newData);

	if (!profile.scheduleChangeNotifyEnabled)
	{
		return;
	}

	std::string addr = profile.getFullAddress();
	if (!ScheduleProcessor::trim(profile.label).empty())
	{
		addr = "[" + ScheduleProcessor::trim(profile.label) + "] " + addr;
	}
	if (addr.empty()) addr = translator.get("notifYourAddress");

	if (todayChanged && curToday)
	{
		std::map<std::string, std::string> vars;
		vars["addr"] = addr;
		vars["intervals"] = buildDayIntervalsSummary(*curToday);
		queueBalloon(
			translator.get("notifChangeTodayTitle"),
			translator.format("notifChangeTodayBody", vars),
			profile.scheduleChangeSoundEnabled,
			SoundPlayer::ALERT_SCHEDULE_CHANGE,
			profile.scheduleChangeSoundFile
		);
	}
	if ((tomorrowNew || tomorrowChanged) && curTomorrow)
	{
		std::map<std::string, std::string> vars;
		vars["addr"] = addr;
		vars["intervals"] = buildDayIntervalsSummary(*curTomorrow);
		const char* bodyKey = tomorrowNew ? "notifChangeTomorrowNewBody" : "notifChangeTomorrowUpdatedBody";
		queueBalloon(
			translator.get("notifChangeTomorrowTitle"),
			translator.format(bodyKey, vars),
			profile.scheduleChangeSoundEnabled,
			SoundPlayer::ALERT_SCHEDULE_CHANGE,
			profile.scheduleChangeSoundFile
		);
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

	// Recompute live schedule transitions immediately for all addresses for current wall-clock time
	if (hasConfig)
	{
		for (size_t i = 0; i < settings.addresses.size(); i++)
		{
			const AddressProfile& p = settings.addresses[i];
			auto rawIt = rawJsonById.find(p.id);
			if (rawIt != rawJsonById.end() && !rawIt->second.empty())
			{
				std::string prevDisp = schedulesById[p.id].fetchedAtDisplay;
				schedulesById[p.id] = ScheduleProcessor::normalizeRawJson(rawIt->second, p);
				schedulesById[p.id].fetchedAtDisplay = prevDisp;
			}
		}
		ui.onScheduleRefreshed(getActiveSchedule());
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
	const ScheduleData& activeData = getActiveSchedule();
	if (!activeData.ok)
	{
		trayMgr.setTooltip("DTEK Monitor");
		return;
	}
	const AddressProfile& active = settings.activeAddress();
	std::string statusStr = activeData.currentOutage.isOutage
		? translator.get("trayPowerOff")
		: translator.get("trayPowerOn");
	std::string gText = ScheduleProcessor::formatGroupLabelForLang(activeData.groupKey, activeData.groupLabel, settings.language);
	std::string prefix = (settings.addresses.size() > 1) ? (active.getDisplayName() + ": ") : "";
	trayMgr.setTooltip("DTEK Monitor - " + prefix + statusStr + " | " + gText);
}

void DtekApp::sendTestNotification(int alertKind, const AddressProfile& previewAddr, const std::string& lang)
{
	Translator tempTr;
	tempTr.setLanguage(lang);

	std::string addr = previewAddr.getFullAddress();
	if (!ScheduleProcessor::trim(previewAddr.label).empty())
	{
		addr = "[" + ScheduleProcessor::trim(previewAddr.label) + "] " + addr;
	}
	if (addr.empty()) addr = tempTr.get("notifYourAddress");

	std::map<std::string, std::string> vars;
	vars["addr"] = addr;

	if (alertKind == SoundPlayer::ALERT_RESTORE)
	{
		int mins = previewAddr.restoreNotifyMinutesBefore;
		vars["mins"] = std::to_string(mins);
		std::string body = (mins == 0)
			? tempTr.format("notifRestoreTestNowBody", vars)
			: tempTr.format("notifRestoreTestBody", vars);
		if (previewAddr.restoreNotifySoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_RESTORE, previewAddr.restoreNotifySoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifRestoreTestTitle"), body);
	}
	else if (alertKind == SoundPlayer::ALERT_SCHEDULE_CHANGE)
	{
		std::string body = tempTr.format("notifChangeTestBody", vars);
		if (previewAddr.scheduleChangeSoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_SCHEDULE_CHANGE, previewAddr.scheduleChangeSoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifChangeTodayTitle"), body);
	}
	else
	{
		vars["mins"] = std::to_string(previewAddr.notifyMinutesBefore);
		std::string body = tempTr.format("notifTestBody", vars);
		if (previewAddr.notifySoundEnabled)
		{
			soundPlayer.playAlertKind(SoundPlayer::ALERT_OUTAGE, previewAddr.notifySoundFile);
		}
		trayMgr.showBalloon(tempTr.get("notifTestTitle"), body);
	}
}

void DtekApp::checkNotifications()
{
	if (!hasConfig)
	{
		return;
	}

	std::string curIsoDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;

	for (size_t aIdx = 0; aIdx < settings.addresses.size(); aIdx++)
	{
		const AddressProfile& profile = settings.addresses[aIdx];
		if (!profile.isComplete()) continue;

		auto sIt = schedulesById.find(profile.id);
		if (sIt == schedulesById.end() || !sIt->second.ok || sIt->second.days.empty())
		{
			continue;
		}
		const ScheduleData& data = sIt->second;

		std::string addr = profile.getFullAddress();
		if (!ScheduleProcessor::trim(profile.label).empty())
		{
			addr = "[" + ScheduleProcessor::trim(profile.label) + "] " + addr;
		}

		// 1. Pre-outage alerts
		if (profile.notificationsEnabled)
		{
			std::string mode = data.hasMultipleGroups ? profile.notifyGroupMode : "all";
			std::vector<AlertEvent> alerts = ScheduleProcessor::findUpcomingOutageAlerts(data.days, profile.notifyMinutesBefore, mode);
			for (size_t i = 0; i < alerts.size(); i++)
			{
				std::string key = curIsoDate + "|" + profile.id + "|" + alerts[i].eventKey + "|" + std::to_string(profile.notifyMinutesBefore);
				if (notifiedEventKeys.find(key) != notifiedEventKeys.end())
				{
					continue;
				}
				notifiedEventKeys.insert(key);

				std::string gKey = !alerts[i].groupKey.empty() ? alerts[i].groupKey : data.groupKey;
				std::string gLbl = !alerts[i].groupLabel.empty() ? alerts[i].groupLabel : data.groupLabel;
				std::string gTxt = ScheduleProcessor::formatGroupLabelForLang(gKey, gLbl, settings.language);

				std::map<std::string, std::string> vars;
				vars["mins"] = std::to_string(alerts[i].minutesUntil);
				vars["start"] = alerts[i].timeStr;
				vars["end"] = alerts[i].endTimeStr;
				vars["addr"] = addr;
				vars["group"] = gTxt.empty() ? "" : (" (" + gTxt + ")");

				queueBalloon(
					translator.get("notifOutageTitle"),
					translator.format("notifOutageBody", vars),
					profile.notifySoundEnabled,
					SoundPlayer::ALERT_OUTAGE,
					profile.notifySoundFile
				);
			}
		}

		// 2. Power-ON (restoration) alerts
		if (profile.restoreNotificationsEnabled)
		{
			std::string mode = data.hasMultipleGroups ? profile.restoreNotifyGroupMode : "all";
			std::vector<AlertEvent> rAlerts = ScheduleProcessor::findUpcomingRestoreAlerts(data.days, profile.restoreNotifyMinutesBefore, mode);
			for (size_t i = 0; i < rAlerts.size(); i++)
			{
				std::string key = curIsoDate + "|" + profile.id + "|" + rAlerts[i].eventKey + "|" + std::to_string(profile.restoreNotifyMinutesBefore);
				if (notifiedEventKeys.find(key) != notifiedEventKeys.end())
				{
					continue;
				}
				notifiedEventKeys.insert(key);

				std::string gKey = !rAlerts[i].groupKey.empty() ? rAlerts[i].groupKey : data.groupKey;
				std::string gLbl = !rAlerts[i].groupLabel.empty() ? rAlerts[i].groupLabel : data.groupLabel;
				std::string gTxt = ScheduleProcessor::formatGroupLabelForLang(gKey, gLbl, settings.language);

				std::map<std::string, std::string> vars;
				vars["mins"] = std::to_string(rAlerts[i].minutesUntil);
				vars["time"] = rAlerts[i].timeStr;
				vars["addr"] = addr;
				vars["group"] = gTxt.empty() ? "" : (" (" + gTxt + ")");

				bool isNow = (rAlerts[i].minutesUntil == 0);
				const char* title = isNow ? translator.get("notifRestoreNowTitle") : translator.get("notifRestoreTitle");
				std::string body = translator.format(isNow ? "notifRestoreNowBody" : "notifRestoreBody", vars);

				queueBalloon(
					title,
					body,
					profile.restoreNotifySoundEnabled,
					SoundPlayer::ALERT_RESTORE,
					profile.restoreNotifySoundFile
				);
			}
		}
	}

	// Only prune keys from previous dates so currently-active alerts never re-fire
	if (notifiedEventKeys.size() > 200)
	{
		for (auto it = notifiedEventKeys.begin(); it != notifiedEventKeys.end(); )
		{
			if (it->rfind(curIsoDate + "|", 0) != 0)
			{
				it = notifiedEventKeys.erase(it);
			}
			else
			{
				++it;
			}
		}
	}
}

void DtekApp::checkPeriodicTasks()
{
	fetcher.tick();
	pumpBalloonQueue();
	pumpFetchQueue();

	ULONGLONG now = GetTickCount64();

	// Re-check notifications & live transitions every 20 seconds
	if (now - lastNotifyCheckTick >= 20000ULL)
	{
		lastNotifyCheckTick = now;
		if (hasConfig)
		{
			for (size_t i = 0; i < settings.addresses.size(); i++)
			{
				const AddressProfile& p = settings.addresses[i];
				auto rawIt = rawJsonById.find(p.id);
				if (rawIt != rawJsonById.end() && !rawIt->second.empty())
				{
					std::string prevDisp = schedulesById[p.id].fetchedAtDisplay;
					schedulesById[p.id] = ScheduleProcessor::normalizeRawJson(rawIt->second, p);
					schedulesById[p.id].fetchedAtDisplay = prevDisp;
				}
			}
			updateTrayTooltip();
		}
		checkNotifications();
	}

	// Delayed refresh after system wake from Sleep / Hibernate
	if (resumeRefreshAtTick > 0 && now >= resumeRefreshAtTick && hasConfig && !fetcher.isBusy() && !ui.isModalOpen())
	{
		resumeRefreshAtTick = 0;
		lastAutoRefreshTick = now;
		enqueueAllAddressesRefresh(true);
		return;
	}

	// Automatic midnight rollover OR periodic background refresh
	if (hasConfig && !fetcher.isBusy() && fetchQueue.empty() && !ui.isModalOpen())
	{
		std::string curDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;
		bool midnightPassed = (!lastKnownKyivDate.empty() && curDate != lastKnownKyivDate);
		ULONGLONG intervalMs = (ULONGLONG)settings.refreshMinutes * 60ULL * 1000ULL;

		if (midnightPassed || (lastAutoRefreshTick > 0 && (now - lastAutoRefreshTick) >= intervalMs))
		{
			lastKnownKyivDate = curDate;
			lastAutoRefreshTick = now;
			enqueueAllAddressesRefresh(midnightPassed);
		}
	}
}

void DtekApp::setupCallbacks()
{
	fetcher.onStatus = [this](const std::string& stage, const std::string& msg)
	{
		ui.setSyncStatus(stage, msg);
	};

	fetcher.onScheduleDone = [this](const std::string& addrId, bool ok, const std::string& rawJson, const std::string& err)
	{
		lastAutoRefreshTick = GetTickCount64();
		lastKnownKyivDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;

		int idx = settings.findAddressIndexById(addrId);
		if (ok && !rawJson.empty() && idx >= 0)
		{
			resumeRetryCount = 0;
			resumeRefreshAtTick = 0;
			AddressProfile& profile = settings.addresses[(size_t)idx];
			rawJsonById[addrId] = rawJson;
			ScheduleData parsed = ScheduleProcessor::normalizeRawJson(rawJson, profile);
			schedulesById[addrId] = parsed;
			settingsMgr.saveScheduleCache(profile, rawJson);

			if (!parsed.groupKey.empty() && parsed.groupKey != profile.fallbackGroup)
			{
				profile.fallbackGroup = parsed.groupKey;
				settingsMgr.saveSettings(settings);
			}
			if (addrId == settings.activeAddress().id)
			{
				ui.onScheduleRefreshed(parsed);
				updateTrayTooltip();
			}
			if (fetchQueue.empty())
			{
				ui.setSyncStatus("ready", "");
			}
			checkScheduleChanges(profile, parsed);
			checkNotifications();
		}
		else if (!err.empty())
		{
			if (resumeRetryCount < 2)
			{
				resumeRetryCount++;
				resumeRefreshAtTick = GetTickCount64() + 15000ULL;
			}
			// If offline/unreachable, clear remaining queued fetches so we don't spam errors
			fetchQueue.clear();
			ui.setSyncStatus("error", err);
		}

		// Continue with next queued address if any
		pumpFetchQueue();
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
		ui.onHousesLoaded(ok, houses, groups, getActiveSchedule());
	};

	uiCallbacks.onRefresh = [this](bool forceReload)
	{
		if (hasConfig)
		{
			resumeRetryCount = 0;
			enqueueAllAddressesRefresh(forceReload);
		}
	};

	uiCallbacks.onOpenSite = [this](const std::string& regionId)
	{
		fetcher.openLiveSite(regionId);
	};

	uiCallbacks.onSelectAddress = [this](int idx)
	{
		if (idx < 0 || idx >= (int)settings.addresses.size())
		{
			return;
		}
		settings.activeAddressIndex = idx;
		settingsMgr.saveSettings(settings);
		const AddressProfile& active = settings.activeAddress();
		ui.onScheduleRefreshed(getActiveSchedule());
		updateTrayTooltip();
		if (active.isComplete() && schedulesById.find(active.id) == schedulesById.end())
		{
			enqueueSingleAddressRefresh(active.id, false);
		}
	};

	uiCallbacks.onQuickSwitchTheme = [this](const std::string& themeName)
	{
		settings.theme = (themeName == "light") ? "light" : "dark";
		ui.queueTheme(settings.theme);
		settingsMgr.saveSettings(settings);
	};

	uiCallbacks.onSaveSettings = [this](const AppSettings& newCfg, bool anyAddrChanged)
	{
		int prevScale = settings.uiScalePercent;
		AppSettings oldCfg = settings;
		settings = newCfg;
		settings.ensureAtLeastOneAddress();
		hasConfig = settings.isComplete();
		translator.setLanguage(settings.language);
		ui.queueTheme(settings.theme);
		if (settings.uiScalePercent != prevScale)
		{
			pendingRebuildScale = computeEffectiveScale(settings.uiScalePercent);
		}
		settingsMgr.saveSettings(settings);
		ui.setConfigPathDisplay(settingsMgr.getConfigPathUtf8());
		notifiedEventKeys.clear();

		// Drop stale data for addresses whose location changed or were removed
		std::set<std::string> validIds;
		for (size_t i = 0; i < settings.addresses.size(); i++)
		{
			const AddressProfile& np = settings.addresses[i];
			validIds.insert(np.id);
			int oldIdx = oldCfg.findAddressIndexById(np.id);
			if (oldIdx >= 0)
			{
				const AddressProfile& op = oldCfg.addresses[(size_t)oldIdx];
				if (op.region != np.region || op.city != np.city || op.street != np.street || op.house != np.house)
				{
					schedulesById.erase(np.id);
					rawJsonById.erase(np.id);
					baselinesById.erase(np.id);
				}
			}
		}
		for (auto it = schedulesById.begin(); it != schedulesById.end(); )
		{
			if (validIds.find(it->first) == validIds.end()) it = schedulesById.erase(it);
			else ++it;
		}
		for (auto it = rawJsonById.begin(); it != rawJsonById.end(); )
		{
			if (validIds.find(it->first) == validIds.end()) it = rawJsonById.erase(it);
			else ++it;
		}
		for (auto it = baselinesById.begin(); it != baselinesById.end(); )
		{
			if (validIds.find(it->first) == validIds.end()) it = baselinesById.erase(it);
			else ++it;
		}

		ui.onScheduleRefreshed(getActiveSchedule());
		updateTrayTooltip();

		if (hasConfig)
		{
			resumeRetryCount = 0;
			enqueueAllAddressesRefresh(anyAddrChanged);
		}
	};

	uiCallbacks.onSwitchDisplayGroup = [this](const std::string& mode)
	{
		settings.activeAddress().displayGroupMode = mode;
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

	uiCallbacks.onTestNotification = [this](int alertKind, const AddressProfile& previewAddr, const std::string& lang)
	{
		sendTestNotification(alertKind, previewAddr, lang);
	};

	uiCallbacks.onModalOpenChanged = [this](bool opened)
	{
		fetcher.setKeepAlive(opened);
		if (!opened)
		{
			pumpFetchQueue();
		}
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
			if (self->hasConfig)
			{
				self->resumeRetryCount = 0;
				self->enqueueAllAddressesRefresh(true);
			}
		}
		else if (cmd == TrayManager::CMD_SETTINGS)
		{
			self->showAndFocusWindow();
			self->ui.openSettingsModal(self->settings, self->schedulesById, !self->hasConfig, self->uiCallbacks);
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

	ui.render(settings, schedulesById, translator, fetcher.isBusy() || !fetchQueue.empty(), hasConfig, uiCallbacks);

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

	// Load cached schedules for all addresses immediately while fresh fetch starts
	if (hasConfig)
	{
		for (size_t i = 0; i < settings.addresses.size(); i++)
		{
			const AddressProfile& p = settings.addresses[i];
			if (!p.isComplete()) continue;
			std::string cachedRaw;
			if (settingsMgr.loadScheduleCache(p, cachedRaw))
			{
				rawJsonById[p.id] = cachedRaw;
				ScheduleData parsed = ScheduleProcessor::normalizeRawJson(cachedRaw, p);
				schedulesById[p.id] = parsed;
				recordScheduleBaseline(p.id, parsed);
			}
		}
		ui.onScheduleRefreshed(getActiveSchedule());
		updateTrayTooltip();
		lastAutoRefreshTick = GetTickCount64();
		enqueueAllAddressesRefresh(false);
	}
	else
	{
		ui.openSettingsModal(settings, schedulesById, true, uiCallbacks);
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
