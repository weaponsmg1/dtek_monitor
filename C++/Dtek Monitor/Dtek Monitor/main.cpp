#include "windows.h"
#include "DtekApp.h"
#include "cstring"

static void enableDpiAwareness()
{
	typedef BOOL(WINAPI* SetDpiAwarenessCtxFn)(HANDLE);
	HMODULE user32 = GetModuleHandleW(L"user32.dll");
	if (user32)
	{
		SetDpiAwarenessCtxFn setCtx = (SetDpiAwarenessCtxFn)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
		if (setCtx)
		{
			// DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4
			if (setCtx((HANDLE)-4))
			{
				return;
			}
		}
	}
	SetProcessDPIAware();
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR lpCmdLine, int)
{
	enableDpiAwareness();
	bool isAutostart = (lpCmdLine && wcsstr(lpCmdLine, L"--autostart") != nullptr);
	DtekApp app;
	return app.run(hInstance, isAutostart);
}
