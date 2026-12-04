#include "TrayManager.h"
#include "Models.h"
#include "cstring"

TrayManager::TrayManager()
{
	ownerHwnd = nullptr;
	trayIcon = nullptr;
	installed = false;
	std::memset(&nid, 0, sizeof(nid));
}

TrayManager::~TrayManager()
{
	destroy();
}

bool TrayManager::init(HWND hwnd, HICON icon)
{
	ownerHwnd = hwnd;
	trayIcon = icon;
	std::memset(&nid, 0, sizeof(nid));
	nid.cbSize = sizeof(NOTIFYICONDATAW);
	nid.hWnd = ownerHwnd;
	nid.uID = 1;
	nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	nid.uCallbackMessage = WM_TRAYICON;
	nid.hIcon = trayIcon;
	wcsncpy_s(nid.szTip, L"DTEK Monitor", _TRUNCATE);

	installed = (Shell_NotifyIconW(NIM_ADD, &nid) == TRUE);
	return installed;
}

void TrayManager::destroy()
{
	if (installed)
	{
		Shell_NotifyIconW(NIM_DELETE, &nid);
		installed = false;
	}
}

void TrayManager::setTooltip(const std::string& textUtf8)
{
	if (!installed)
	{
		return;
	}
	std::wstring w = ScheduleProcessor::utf8ToWide(textUtf8);
	nid.uFlags = NIF_TIP;
	wcsncpy_s(nid.szTip, w.c_str(), _TRUNCATE);
	Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void TrayManager::showBalloon(const std::string& titleUtf8, const std::string& bodyUtf8)
{
	if (!installed)
	{
		return;
	}
	std::wstring wTitle = ScheduleProcessor::utf8ToWide(titleUtf8);
	std::wstring wBody = ScheduleProcessor::utf8ToWide(bodyUtf8);

	nid.uFlags = NIF_INFO;
	nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
	wcsncpy_s(nid.szInfoTitle, wTitle.c_str(), _TRUNCATE);
	wcsncpy_s(nid.szInfo, wBody.c_str(), _TRUNCATE);
	Shell_NotifyIconW(NIM_MODIFY, &nid);
}

void TrayManager::showContextMenu(const Translator& translator)
{
	HMENU menu = CreatePopupMenu();
	if (!menu)
	{
		return;
	}

	std::wstring openStr = ScheduleProcessor::utf8ToWide(translator.get("trayOpen"));
	std::wstring refreshStr = ScheduleProcessor::utf8ToWide(translator.get("trayRefresh"));
	std::wstring settingsStr = ScheduleProcessor::utf8ToWide(translator.get("traySettings"));
	std::wstring exitStr = ScheduleProcessor::utf8ToWide(translator.get("trayQuit"));

	AppendMenuW(menu, MF_STRING, CMD_OPEN, openStr.c_str());
	AppendMenuW(menu, MF_STRING, CMD_REFRESH, refreshStr.c_str());
	AppendMenuW(menu, MF_STRING, CMD_SETTINGS, settingsStr.c_str());
	AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
	AppendMenuW(menu, MF_STRING, CMD_EXIT, exitStr.c_str());

	POINT pt;
	GetCursorPos(&pt);
	SetForegroundWindow(ownerHwnd);
	TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, ownerHwnd, nullptr);
	PostMessageW(ownerHwnd, WM_NULL, 0, 0);
	DestroyMenu(menu);
}
