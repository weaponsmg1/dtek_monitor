#pragma once

#include "windows.h"
#include "Models.h"
#include "string"
#include "map"
#include "vector"
#include "functional"
#include "vendor/webview2/WebView2.h"

class DtekFetcher
{
public:
	enum TaskKind
	{
		TASK_NONE = 0,
		TASK_SCHEDULE = 1,
		TASK_DIRECTORY = 2,
		TASK_HOUSES = 3
	};

	std::function<void(const std::string&, const std::string&)> onStatus;
	std::function<void(const std::string&, bool, const std::string&, const std::string&)> onScheduleDone;
	std::function<void(bool, const AddressDirectory&, const std::string&)> onDirectoryDone;
	std::function<void(bool, const std::vector<std::string>&, const std::map<std::string, HouseGroupEntry>&, const std::string&)> onHousesDone;

private:
	HINSTANCE hInstance;
	HWND helperHwnd;
	std::wstring userDataDir;

	ICoreWebView2Environment* env;
	ICoreWebView2Controller* controller;
	ICoreWebView2* webview;
	EventRegistrationToken webMessageToken;
	EventRegistrationToken resourceFilterToken;
	EventRegistrationToken navCompletedToken;

	bool initializing;
	bool ready;
	bool blockHeavyAssets;
	bool helperVisible;
	bool keepAliveForModal;

	std::string loadedRegionId;
	std::string loadedKyivDate;
	ULONGLONG loadedAtTick;
	ULONGLONG lastActivityTick;

	TaskKind activeTask;
	bool waitingForPage;
	bool waitingForScriptResult;
	bool verificationShown;
	bool verificationProbePending;
	ULONGLONG taskStartTick;
	ULONGLONG lastPollTick;

	AddressProfile pendingProfile;
	std::string pendingRegionId;
	std::string pendingCity;
	std::string pendingStreet;
	bool pendingForceReload;

	int directoryRetryCount;
	ULONGLONG directoryRetryAtTick;
	std::string directoryRetryRegionId;

	std::map<std::string, std::map<std::string, std::string>> presetNamesCache;

	static LRESULT CALLBACK helperWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
	bool ensureHelperWindow();
	void ensureWebView();
	void attachWebViewHandlers();
	void startPendingTask();
	void navigateForRegion(const RegionInfo& region);
	void pollPageReady();
	void probeVerificationOrOffline();
	void runActiveExtractionScript();
	void handleWebMessage(const std::string& jsonMsg);
	void emitStatus(const std::string& stage, const std::string& message);
	void finishTaskWithError(const std::string& err);

public:
	DtekFetcher();
	~DtekFetcher();

	void init(HINSTANCE inst, const std::wstring& webViewDataDir);
	void shutdown();
	void releaseIdleWebView();
	void resetAfterResume();
	void setKeepAlive(bool keep);
	bool isBusy() const;

	void requestSchedule(const AddressProfile& profile, bool forceReload);
	void requestDirectory(const std::string& regionId);
	void requestHouses(const std::string& regionId, const std::string& city, const std::string& street);
	void openLiveSite(const std::string& regionId);

	void tick();
};
