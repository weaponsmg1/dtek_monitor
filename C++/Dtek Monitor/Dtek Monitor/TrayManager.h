#pragma once

#include "windows.h"
#include "shellapi.h"
#include "string"
#include "Translator.h"

class TrayManager
{
public:
	static const UINT WM_TRAYICON = WM_APP + 101;
	static const UINT CMD_OPEN = 3001;
	static const UINT CMD_REFRESH = 3002;
	static const UINT CMD_SETTINGS = 3003;
	static const UINT CMD_EXIT = 3004;

private:
	HWND ownerHwnd;
	HICON trayIcon;
	bool installed;
	NOTIFYICONDATAW nid;

public:
	TrayManager();
	~TrayManager();

	bool init(HWND hwnd, HICON icon);
	void destroy();
	void setTooltip(const std::string& textUtf8);
	void showBalloon(const std::string& titleUtf8, const std::string& bodyUtf8);
	void showContextMenu(const Translator& translator);
};
