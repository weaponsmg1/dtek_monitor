#include "DtekFetcher.h"
#include "algorithm"
#include "atomic"
#include "vendor/json/json.hpp"

using Json = nlohmann::json;

template <typename TInterface, typename TFunc>
class SimpleComHandler : public TInterface
{
private:
	std::atomic<ULONG> refCount;
	TFunc callback;

public:
	SimpleComHandler(TFunc cb) : refCount(1), callback(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (!ppv)
		{
			return E_POINTER;
		}
		if (riid == IID_IUnknown || riid == __uuidof(TInterface))
		{
			*ppv = static_cast<TInterface*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}

	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0)
		{
			delete this;
		}
		return c;
	}

	template <typename... Args>
	HRESULT invokeImpl(Args... args)
	{
		return callback(args...);
	}
};

class EnvCompletedHandler : public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(HRESULT, ICoreWebView2Environment*)> fn;

public:
	EnvCompletedHandler(std::function<HRESULT(HRESULT, ICoreWebView2Environment*)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(HRESULT res, ICoreWebView2Environment* createdEnv) override
	{
		return fn(res, createdEnv);
	}
};

class ControllerCompletedHandler : public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(HRESULT, ICoreWebView2Controller*)> fn;

public:
	ControllerCompletedHandler(std::function<HRESULT(HRESULT, ICoreWebView2Controller*)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(HRESULT res, ICoreWebView2Controller* createdCtrl) override
	{
		return fn(res, createdCtrl);
	}
};

class WebMessageHandler : public ICoreWebView2WebMessageReceivedEventHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*)> fn;

public:
	WebMessageHandler(std::function<HRESULT(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2WebMessageReceivedEventHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2WebMessageReceivedEventArgs* args) override
	{
		return fn(sender, args);
	}
};

class ResourceRequestedHandler : public ICoreWebView2WebResourceRequestedEventHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs*)> fn;

public:
	ResourceRequestedHandler(std::function<HRESULT(ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs*)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2WebResourceRequestedEventHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2WebResourceRequestedEventArgs* args) override
	{
		return fn(sender, args);
	}
};

class ExecScriptHandler : public ICoreWebView2ExecuteScriptCompletedHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(HRESULT, LPCWSTR)> fn;

public:
	ExecScriptHandler(std::function<HRESULT(HRESULT, LPCWSTR)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2ExecuteScriptCompletedHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(HRESULT err, LPCWSTR resultJson) override
	{
		return fn(err, resultJson);
	}
};

class NavCompletedHandler : public ICoreWebView2NavigationCompletedEventHandler
{
private:
	std::atomic<ULONG> refCount;
	std::function<HRESULT(ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*)> fn;

public:
	NavCompletedHandler(std::function<HRESULT(ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*)> cb) : refCount(1), fn(cb)
	{
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (riid == IID_IUnknown || riid == IID_ICoreWebView2NavigationCompletedEventHandler)
		{
			*ppv = this;
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refCount;
	}
	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG c = --refCount;
		if (c == 0) delete this;
		return c;
	}

	HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender, ICoreWebView2NavigationCompletedEventArgs* args) override
	{
		return fn(sender, args);
	}
};

static const char* JS_EXTRACT_HELPER = R"JS(
function extractJsonAssignment(text, marker) {
  var idx = text.indexOf(marker);
  if (idx === -1) return null;
  var eq = text.indexOf('=', idx + marker.length);
  if (eq === -1) return null;
  var start = eq + 1;
  while (start < text.length && /\s/.test(text[start])) start++;
  var openCh = text[start];
  if (openCh !== '{' && openCh !== '[') return null;
  var closeCh = openCh === '[' ? ']' : '}';
  var depth = 0, inStr = false, quote = '', escaped = false;
  for (var i = start; i < text.length; i++) {
    var ch = text[i];
    if (inStr) {
      if (escaped) escaped = false;
      else if (ch === '\\') escaped = true;
      else if (ch === quote) inStr = false;
    } else {
      if (ch === '"' || ch === "'") { inStr = true; quote = ch; }
      else if (ch === openCh) depth++;
      else if (ch === closeCh) {
        depth--;
        if (depth === 0) {
          try { return JSON.parse(text.slice(start, i + 1)); } catch (_e) { return null; }
        }
      }
    }
  }
  return null;
}
)JS";

DtekFetcher::DtekFetcher()
{
	hInstance = nullptr;
	helperHwnd = nullptr;
	env = nullptr;
	controller = nullptr;
	webview = nullptr;
	webMessageToken.value = 0;
	resourceFilterToken.value = 0;
	navCompletedToken.value = 0;
	initializing = false;
	ready = false;
	blockHeavyAssets = true;
	helperVisible = false;
	keepAliveForModal = false;
	loadedAtTick = 0;
	lastActivityTick = 0;
	activeTask = TASK_NONE;
	waitingForPage = false;
	waitingForScriptResult = false;
	verificationShown = false;
	verificationProbePending = false;
	taskStartTick = 0;
	lastPollTick = 0;
	pendingForceReload = false;
	directoryRetryCount = 0;
	directoryRetryAtTick = 0;
}

DtekFetcher::~DtekFetcher()
{
	shutdown();
}

void DtekFetcher::init(HINSTANCE inst, const std::wstring& webViewDataDir)
{
	hInstance = inst;
	userDataDir = webViewDataDir;
}

LRESULT CALLBACK DtekFetcher::helperWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	DtekFetcher* self = (DtekFetcher*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
	if (msg == WM_SIZE && self && self->controller)
	{
		RECT rc;
		GetClientRect(hwnd, &rc);
		self->controller->put_Bounds(rc);
		return 0;
	}
	if (msg == WM_CLOSE && self)
	{
		ShowWindow(hwnd, SW_HIDE);
		self->helperVisible = false;
		self->blockHeavyAssets = true;
		return 0;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

bool DtekFetcher::ensureHelperWindow()
{
	if (helperHwnd && IsWindow(helperHwnd))
	{
		return true;
	}

	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = helperWndProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = L"DtekMonitorWebViewHelperClass";
	RegisterClassExW(&wc);

	helperHwnd = CreateWindowExW(
		0,
		wc.lpszClassName,
		L"DTEK Monitor - DTEK Website",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 1024, 760,
		nullptr, nullptr, hInstance, nullptr
	);
	if (!helperHwnd)
	{
		return false;
	}
	SetWindowLongPtrW(helperHwnd, GWLP_USERDATA, (LONG_PTR)this);
	return true;
}

void DtekFetcher::releaseIdleWebView()
{
	if (webview)
	{
		webview->remove_WebMessageReceived(webMessageToken);
		webview->remove_WebResourceRequested(resourceFilterToken);
		webview->remove_NavigationCompleted(navCompletedToken);
		webview->Release();
		webview = nullptr;
	}
	if (controller)
	{
		controller->Close();
		controller->Release();
		controller = nullptr;
	}
	if (env)
	{
		env->Release();
		env = nullptr;
	}
	ready = false;
	initializing = false;
	loadedRegionId.clear();
	loadedAtTick = 0;
}

void DtekFetcher::shutdown()
{
	activeTask = TASK_NONE;
	waitingForPage = false;
	waitingForScriptResult = false;
	releaseIdleWebView();
	if (helperHwnd && IsWindow(helperHwnd))
	{
		DestroyWindow(helperHwnd);
		helperHwnd = nullptr;
	}
}

void DtekFetcher::setKeepAlive(bool keep)
{
	keepAliveForModal = keep;
	lastActivityTick = GetTickCount64();
}

void DtekFetcher::resetAfterResume()
{
	activeTask = TASK_NONE;
	waitingForPage = false;
	waitingForScriptResult = false;
	verificationShown = false;
	verificationProbePending = false;
	directoryRetryAtTick = 0;
	directoryRetryCount = 0;
	loadedAtTick = 0;
	releaseIdleWebView();
}

bool DtekFetcher::isBusy() const
{
	return activeTask != TASK_NONE;
}

void DtekFetcher::emitStatus(const std::string& stage, const std::string& message)
{
	if (onStatus)
	{
		onStatus(stage, message);
	}
}

void DtekFetcher::finishTaskWithError(const std::string& err)
{
	TaskKind finished = activeTask;
	std::string finishedAddrId = pendingProfile.id;
	activeTask = TASK_NONE;
	waitingForPage = false;
	waitingForScriptResult = false;
	verificationProbePending = false;
	lastActivityTick = GetTickCount64();

	if (verificationShown && helperHwnd)
	{
		ShowWindow(helperHwnd, SW_HIDE);
		helperVisible = false;
		verificationShown = false;
		blockHeavyAssets = true;
	}

	if (finished == TASK_SCHEDULE)
	{
		emitStatus("error", err);
	}

	if (finished == TASK_SCHEDULE && onScheduleDone)
	{
		onScheduleDone(finishedAddrId, false, "", err);
	}
	else if (finished == TASK_DIRECTORY)
	{
		if (directoryRetryCount < 4)
		{
			directoryRetryCount++;
			directoryRetryRegionId = pendingRegionId;
			directoryRetryAtTick = GetTickCount64() + 1500ULL;
			return;
		}
		if (onDirectoryDone)
		{
			AddressDirectory emptyDir;
			onDirectoryDone(false, emptyDir, err);
		}
	}
	else if (finished == TASK_HOUSES && onHousesDone)
	{
		std::vector<std::string> emptyH;
		std::map<std::string, HouseGroupEntry> emptyG;
		onHousesDone(false, emptyH, emptyG, err);
	}
}

void DtekFetcher::ensureWebView()
{
	if (ready || initializing)
	{
		return;
	}
	if (!ensureHelperWindow())
	{
		finishTaskWithError("Failed to create WebView2 helper window.");
		return;
	}

	initializing = true;
	if (activeTask == TASK_SCHEDULE)
	{
		emitStatus("loading", u8"Підключення до ДТЕК...");
	}

	auto* envHandler = new EnvCompletedHandler([this](HRESULT hr, ICoreWebView2Environment* createdEnv) -> HRESULT
	{
		if (FAILED(hr) || !createdEnv)
		{
			initializing = false;
			finishTaskWithError(u8"Microsoft Edge WebView2 Runtime не знайдено. Встановіть WebView2 Runtime.");
			return S_OK;
		}
		env = createdEnv;
		env->AddRef();

		auto* ctrlHandler = new ControllerCompletedHandler([this](HRESULT chr, ICoreWebView2Controller* createdCtrl) -> HRESULT
		{
			initializing = false;
			if (FAILED(chr) || !createdCtrl)
			{
				finishTaskWithError(u8"Не вдалося ініціалізувати контролер WebView2.");
				return S_OK;
			}
			controller = createdCtrl;
			controller->AddRef();
			controller->get_CoreWebView2(&webview);

			RECT rc;
			GetClientRect(helperHwnd, &rc);
			controller->put_Bounds(rc);
			controller->put_IsVisible(TRUE);

			attachWebViewHandlers();
			ready = true;
			lastActivityTick = GetTickCount64();

			if (activeTask != TASK_NONE)
			{
				startPendingTask();
			}
			else if (helperVisible && !pendingRegionId.empty())
			{
				RegionInfo reg = ScheduleProcessor::getRegionById(pendingRegionId);
				webview->Navigate(ScheduleProcessor::utf8ToWide(reg.siteUrl).c_str());
			}
			return S_OK;
		});

		HRESULT cHr = env->CreateCoreWebView2Controller(helperHwnd, ctrlHandler);
		ctrlHandler->Release();
		if (FAILED(cHr))
		{
			initializing = false;
			finishTaskWithError(u8"Помилка створення WebView2 контролера.");
		}
		return S_OK;
	});

	HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(nullptr, userDataDir.c_str(), nullptr, envHandler);
	envHandler->Release();
	if (FAILED(hr))
	{
		initializing = false;
		finishTaskWithError(u8"Microsoft Edge WebView2 Runtime недоступний.");
	}
}

void DtekFetcher::attachWebViewHandlers()
{
	if (!webview)
	{
		return;
	}

	webview->AddWebResourceRequestedFilter(L"*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_IMAGE);
	webview->AddWebResourceRequestedFilter(L"*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_STYLESHEET);
	webview->AddWebResourceRequestedFilter(L"*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_FONT);
	webview->AddWebResourceRequestedFilter(L"*", COREWEBVIEW2_WEB_RESOURCE_CONTEXT_MEDIA);

	auto* resHandler = new ResourceRequestedHandler([this](ICoreWebView2*, ICoreWebView2WebResourceRequestedEventArgs* args) -> HRESULT
	{
		if (!blockHeavyAssets || !env)
		{
			return S_OK;
		}
		ICoreWebView2WebResourceResponse* emptyResp = nullptr;
		if (SUCCEEDED(env->CreateWebResourceResponse(nullptr, 403, L"Blocked", L"", &emptyResp)) && emptyResp)
		{
			args->put_Response(emptyResp);
			emptyResp->Release();
		}
		return S_OK;
	});
	webview->add_WebResourceRequested(resHandler, &resourceFilterToken);
	resHandler->Release();

	auto* msgHandler = new WebMessageHandler([this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT
	{
		LPWSTR rawMsg = nullptr;
		if (SUCCEEDED(args->get_WebMessageAsJson(&rawMsg)) && rawMsg)
		{
			std::string utf8 = ScheduleProcessor::wideToUtf8(rawMsg);
			CoTaskMemFree(rawMsg);
			handleWebMessage(utf8);
		}
		return S_OK;
	});
	webview->add_WebMessageReceived(msgHandler, &webMessageToken);
	msgHandler->Release();

	auto* navHandler = new NavCompletedHandler([this](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT
	{
		if (!args || !waitingForPage || activeTask == TASK_NONE)
		{
			return S_OK;
		}
		BOOL isSuccess = FALSE;
		args->get_IsSuccess(&isSuccess);
		if (!isSuccess)
		{
			COREWEBVIEW2_WEB_ERROR_STATUS errStatus = COREWEBVIEW2_WEB_ERROR_STATUS_UNKNOWN;
			args->get_WebErrorStatus(&errStatus);
			// Ignore canceled navigations caused by starting a new navigation
			if (errStatus == COREWEBVIEW2_WEB_ERROR_STATUS_OPERATION_CANCELED)
			{
				return S_OK;
			}
			// Any network / DNS / offline / timeout failure must fail cleanly without opening an empty window!
			if (!helperVisible || verificationShown)
			{
				finishTaskWithError(u8"Немає підключення до інтернету або сайт ДТЕК недоступний.");
			}
		}
		return S_OK;
	});
	webview->add_NavigationCompleted(navHandler, &navCompletedToken);
	navHandler->Release();
}

void DtekFetcher::navigateForRegion(const RegionInfo& region)
{
	if (!webview)
	{
		return;
	}
	blockHeavyAssets = !helperVisible;
	if (activeTask == TASK_SCHEDULE)
	{
		emitStatus("loading", std::string(u8"Підключення до ") + region.operatorUk + "...");
	}
	std::wstring wUrl = ScheduleProcessor::utf8ToWide(region.siteUrl);
	webview->Navigate(wUrl.c_str());
	waitingForPage = true;
	waitingForScriptResult = false;
	verificationShown = false;
	verificationProbePending = false;
	taskStartTick = GetTickCount64();
	lastPollTick = 0;
}

void DtekFetcher::startPendingTask()
{
	if (!ready || !webview || activeTask == TASK_NONE)
	{
		return;
	}

	RegionInfo region = ScheduleProcessor::getRegionById(pendingRegionId);
	std::string curKyivDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;
	ULONGLONG now = GetTickCount64();

	bool needNavigate = pendingForceReload ||
		(loadedRegionId != region.id) ||
		(loadedKyivDate != curKyivDate) ||
		(loadedAtTick == 0) ||
		(activeTask == TASK_SCHEDULE && (now - loadedAtTick) > 5ULL * 60ULL * 1000ULL);

	if (needNavigate)
	{
		navigateForRegion(region);
	}
	else
	{
		waitingForPage = false;
		runActiveExtractionScript();
	}
}

void DtekFetcher::requestSchedule(const AddressProfile& profile, bool forceReload)
{
	directoryRetryAtTick = 0;
	pendingProfile = profile;
	pendingRegionId = profile.region;
	pendingForceReload = forceReload;
	activeTask = TASK_SCHEDULE;
	lastActivityTick = GetTickCount64();

	if (!ready)
	{
		ensureWebView();
	}
	else
	{
		startPendingTask();
	}
}

void DtekFetcher::requestDirectory(const std::string& regionId)
{
	directoryRetryCount = 0;
	directoryRetryAtTick = 0;
	directoryRetryRegionId = regionId;
	pendingRegionId = regionId;
	pendingForceReload = false;
	activeTask = TASK_DIRECTORY;
	lastActivityTick = GetTickCount64();

	if (!ready)
	{
		ensureWebView();
	}
	else
	{
		startPendingTask();
	}
}

void DtekFetcher::requestHouses(const std::string& regionId, const std::string& city, const std::string& street)
{
	directoryRetryAtTick = 0;
	pendingRegionId = regionId;
	pendingCity = city;
	pendingStreet = street;
	pendingForceReload = false;
	activeTask = TASK_HOUSES;
	lastActivityTick = GetTickCount64();

	if (!ready)
	{
		ensureWebView();
	}
	else
	{
		startPendingTask();
	}
}

void DtekFetcher::openLiveSite(const std::string& regionId)
{
	pendingRegionId = regionId;
	blockHeavyAssets = false;
	helperVisible = true;
	lastActivityTick = GetTickCount64();

	if (ensureHelperWindow())
	{
		ShowWindow(helperHwnd, SW_SHOW);
		SetForegroundWindow(helperHwnd);
	}
	if (!ready)
	{
		ensureWebView();
	}
	else if (webview)
	{
		RegionInfo reg = ScheduleProcessor::getRegionById(regionId);
		webview->Navigate(ScheduleProcessor::utf8ToWide(reg.siteUrl).c_str());
	}
}

void DtekFetcher::pollPageReady()
{
	if (!webview || !waitingForPage)
	{
		return;
	}
	RegionInfo reg = ScheduleProcessor::getRegionById(pendingRegionId);

	std::string js;
	if (activeTask == TASK_DIRECTORY)
	{
		js = R"JS(
(function() {
  try {
    var scripts = document.querySelectorAll('script');
    for (var i = 0; i < scripts.length; i++) {
      var t = scripts[i].textContent || '';
      if (t.indexOf('DisconSchedule.streets') !== -1) {
        return true;
      }
    }
    return false;
  } catch (e) {
    return false;
  }
})();
)JS";
	}
	else
	{
		js = R"JS(
(function() {
  try {
    var scripts = document.querySelectorAll('script');
    for (var i = 0; i < scripts.length; i++) {
      var t = scripts[i].textContent || '';
      if (t.indexOf('DisconSchedule.fact') !== -1 || t.indexOf('DisconSchedule.streets') !== -1) {
        return true;
      }
    }
    return Boolean(document.querySelector('#discon_form, #city, #street'));
  } catch (e) {
    return false;
  }
})();
)JS";
	}

	std::wstring wJs = ScheduleProcessor::utf8ToWide(js);
	auto* handler = new ExecScriptHandler([this, reg](HRESULT hr, LPCWSTR result) -> HRESULT
	{
		if (!waitingForPage || activeTask == TASK_NONE)
		{
			return S_OK;
		}
		if (SUCCEEDED(hr) && result && std::wstring(result) == L"true")
		{
			waitingForPage = false;
			loadedRegionId = reg.id;
			loadedAtTick = GetTickCount64();
			loadedKyivDate = ScheduleProcessor::getCurrentKyivDateTime().isoDate;

			if (verificationShown && helperHwnd)
			{
				ShowWindow(helperHwnd, SW_HIDE);
				helperVisible = false;
				verificationShown = false;
				blockHeavyAssets = true;
			}
			runActiveExtractionScript();
		}
		return S_OK;
	});

	webview->ExecuteScript(wJs.c_str(), handler);
	handler->Release();
}

void DtekFetcher::runActiveExtractionScript()
{
	if (!webview || activeTask == TASK_NONE || waitingForScriptResult)
	{
		return;
	}
	waitingForScriptResult = true;
	taskStartTick = GetTickCount64();
	RegionInfo region = ScheduleProcessor::getRegionById(pendingRegionId);

	std::string js;
	if (activeTask == TASK_DIRECTORY)
	{
		js = std::string("(function(){") + JS_EXTRACT_HELPER + R"JS(
  var streets = null, preset = null;
  var scripts = document.querySelectorAll('script');
  for (var i = 0; i < scripts.length; i++) {
    var txt = scripts[i].textContent || '';
    if (!streets && txt.indexOf('DisconSchedule.streets') !== -1) streets = extractJsonAssignment(txt, 'DisconSchedule.streets');
    if (!preset && txt.indexOf('DisconSchedule.preset') !== -1) preset = extractJsonAssignment(txt, 'DisconSchedule.preset');
  }
  window.chrome.webview.postMessage({ kind: 'directory', streets: streets, preset: preset });
})();
)JS";
	}
	else if (activeTask == TASK_HOUSES)
	{
		Json args;
		args["hasCity"] = region.hasCity;
		args["city"] = pendingCity;
		args["street"] = pendingStreet;
		js = std::string("(async function(){ var args = ") + args.dump() + ";" + R"JS(
  try {
    var csrfMeta = document.querySelector('meta[name="csrf-token"]');
    var csrfToken = csrfMeta ? (csrfMeta.getAttribute('content') || '') : '';
    var ajaxMeta = document.querySelector('meta[name="ajaxUrl"]');
    var ajaxUrl = (ajaxMeta && ajaxMeta.getAttribute('content')) ? ajaxMeta.getAttribute('content') : '/ua/ajax';
    var body = new URLSearchParams();
    body.append('method', 'getHomeNum');
    var idx = 0;
    if (args.hasCity) {
      body.append('data[' + idx + '][name]', 'city');
      body.append('data[' + idx + '][value]', args.city);
      idx++;
    }
    body.append('data[' + idx + '][name]', 'street');
    body.append('data[' + idx + '][value]', args.street);
    idx++;
    body.append('data[' + idx + '][name]', 'updateFact');
    body.append('data[' + idx + '][value]', '01.01.2000 00:00');
    var headers = { 'Content-Type': 'application/x-www-form-urlencoded; charset=UTF-8', 'X-Requested-With': 'XMLHttpRequest' };
    if (csrfToken) headers['X-CSRF-Token'] = csrfToken;
    var res = await fetch(ajaxUrl, { method: 'POST', credentials: 'same-origin', headers: headers, body: body.toString() });
    var text = await res.text();
    var parsed = null;
    try { parsed = JSON.parse(text); } catch (_e) {}
    window.chrome.webview.postMessage({ kind: 'houses', ajax: parsed });
  } catch (err) {
    window.chrome.webview.postMessage({ kind: 'houses', error: String(err) });
  }
})();
)JS";
	}
	else if (activeTask == TASK_SCHEDULE)
	{
		emitStatus("parsing", u8"Отримання графіка та статусу...");
		Json cfg;
		cfg["hasCity"] = region.hasCity;
		cfg["city"] = pendingProfile.city;
		cfg["street"] = pendingProfile.street;
		cfg["house"] = pendingProfile.house;

		js = std::string("(async function(){ var cfg = ") + cfg.dump() + ";" + JS_EXTRACT_HELPER + R"JS(
  var fact = null, preset = null, streets = null;
  var scripts = document.querySelectorAll('script');
  for (var i = 0; i < scripts.length; i++) {
    var txt = scripts[i].textContent || '';
    if (!fact && txt.indexOf('DisconSchedule.fact') !== -1) fact = extractJsonAssignment(txt, 'DisconSchedule.fact');
    if (!preset && txt.indexOf('DisconSchedule.preset') !== -1) preset = extractJsonAssignment(txt, 'DisconSchedule.preset');
    if (!streets && txt.indexOf('DisconSchedule.streets') !== -1) streets = extractJsonAssignment(txt, 'DisconSchedule.streets');
  }
  var csrfMeta = document.querySelector('meta[name="csrf-token"]');
  var csrfToken = csrfMeta ? (csrfMeta.getAttribute('content') || '') : '';
  var ajaxMeta = document.querySelector('meta[name="ajaxUrl"]');
  var ajaxUrl = (ajaxMeta && ajaxMeta.getAttribute('content')) ? ajaxMeta.getAttribute('content') : '/ua/ajax';

  async function postHomeNum(cityVal, streetVal) {
    var body = new URLSearchParams();
    body.append('method', 'getHomeNum');
    var idx = 0;
    if (cfg.hasCity) {
      body.append('data[' + idx + '][name]', 'city');
      body.append('data[' + idx + '][value]', cityVal);
      idx++;
    }
    body.append('data[' + idx + '][name]', 'street');
    body.append('data[' + idx + '][value]', streetVal);
    idx++;
    body.append('data[' + idx + '][name]', 'updateFact');
    body.append('data[' + idx + '][value]', '01.01.2000 00:00');
    var headers = { 'Content-Type': 'application/x-www-form-urlencoded; charset=UTF-8', 'X-Requested-With': 'XMLHttpRequest' };
    if (csrfToken) headers['X-CSRF-Token'] = csrfToken;
    var res = await fetch(ajaxUrl, { method: 'POST', credentials: 'same-origin', headers: headers, body: body.toString() });
    var text = await res.text();
    try { return { status: res.status, json: JSON.parse(text) }; } catch (_e) { return { status: res.status, raw: text.slice(0, 120) }; }
  }

  var ajaxResult = null, ajaxError = null;
  try {
    var resp = await postHomeNum(cfg.city, cfg.street);
    if (resp && resp.json) ajaxResult = resp.json;
    else if (resp && resp.raw) ajaxError = 'HTTP ' + resp.status;
  } catch (err) {
    ajaxError = String(err);
  }
  window.chrome.webview.postMessage({ kind: 'schedule', fact: fact, preset: preset, ajax: ajaxResult, ajaxError: ajaxError });
})();
)JS";
	}

	std::wstring wJs = ScheduleProcessor::utf8ToWide(js);
	webview->ExecuteScript(wJs.c_str(), nullptr);
}

void DtekFetcher::handleWebMessage(const std::string& jsonMsg)
{
	waitingForScriptResult = false;
	lastActivityTick = GetTickCount64();

	Json msg;
	try
	{
		msg = Json::parse(jsonMsg);
	}
	catch (...)
	{
		finishTaskWithError("Failed to parse WebView2 JSON message.");
		return;
	}

	std::string kind = msg.value("kind", "");
	RegionInfo region = ScheduleProcessor::getRegionById(pendingRegionId);

	if (kind == "directory")
	{
		activeTask = TASK_NONE;
		if (msg.contains("preset") && msg["preset"].is_object() && msg["preset"].contains("sch_names") && msg["preset"]["sch_names"].is_object())
		{
			std::map<std::string, std::string> names;
			for (auto it = msg["preset"]["sch_names"].begin(); it != msg["preset"]["sch_names"].end(); ++it)
			{
				if (it.value().is_string()) names[it.key()] = it.value().get<std::string>();
			}
			presetNamesCache[region.id] = names;
		}

		AddressDirectory dir;
		dir.regionId = region.id;
		dir.hasCity = region.hasCity;

		if (msg.contains("streets") && !msg["streets"].is_null())
		{
			const Json& st = msg["streets"];
			if (!region.hasCity || st.is_array())
			{
				dir.hasCity = false;
				std::string fixed = !region.fixedCity.empty() ? region.fixedCity : region.nameUk;
				dir.cities.push_back(fixed);
				std::vector<std::string> list;
				if (st.is_array())
				{
					for (size_t i = 0; i < st.size(); i++)
					{
						if (st[i].is_string()) list.push_back(st[i].get<std::string>());
					}
				}
				dir.streetsByCity[fixed] = list;
				dir.loaded = !list.empty();
			}
			else if (st.is_object())
			{
				for (auto it = st.begin(); it != st.end(); ++it)
				{
					dir.cities.push_back(it.key());
					std::vector<std::string> list;
					if (it.value().is_array())
					{
						for (size_t k = 0; k < it.value().size(); k++)
						{
							if (it.value()[k].is_string()) list.push_back(it.value()[k].get<std::string>());
						}
					}
					dir.streetsByCity[it.key()] = list;
				}
				dir.loaded = !dir.cities.empty();
			}
		}

		if (!dir.loaded && directoryRetryCount < 4)
		{
			directoryRetryCount++;
			directoryRetryRegionId = region.id;
			directoryRetryAtTick = GetTickCount64() + 1500ULL;
			return;
		}

		directoryRetryCount = 0;
		directoryRetryAtTick = 0;
		if (onDirectoryDone)
		{
			onDirectoryDone(dir.loaded, dir, dir.loaded ? "" : u8"Не вдалося зчитати довідник.");
		}
		return;
	}

	if (kind == "houses")
	{
		activeTask = TASK_NONE;
		std::vector<std::string> houses;
		std::map<std::string, HouseGroupEntry> groupsByHouse;
		const std::map<std::string, std::string>& schNames = presetNamesCache[region.id];

		if (msg.contains("ajax") && msg["ajax"].is_object() && msg["ajax"].contains("data") && msg["ajax"]["data"].is_object())
		{
			const Json& hMap = msg["ajax"]["data"];
			for (auto it = hMap.begin(); it != hMap.end(); ++it)
			{
				houses.push_back(it.key());
				if (it.value().is_object() && it.value().contains("sub_type_reason"))
				{
					std::vector<std::string> rawG;
					const Json& r = it.value()["sub_type_reason"];
					if (r.is_array())
					{
						for (size_t k = 0; k < r.size(); k++)
						{
							if (r[k].is_string()) rawG.push_back(r[k].get<std::string>());
						}
					}
					else if (r.is_string())
					{
						rawG.push_back(r.get<std::string>());
					}
					std::vector<GroupInfo> norm = ScheduleProcessor::normalizeGroupList(rawG, schNames);
					if (!norm.empty())
					{
						HouseGroupEntry entry;
						entry.groupKey = norm[0].groupKey;
						entry.groups = norm;
						for (size_t k = 0; k < norm.size(); k++)
						{
							if (k > 0) entry.groupLabel += " / ";
							entry.groupLabel += norm[k].groupLabel;
						}
						groupsByHouse[it.key()] = entry;
					}
				}
			}
			std::sort(houses.begin(), houses.end(), ScheduleProcessor::naturalCompareUk);
		}

		if (onHousesDone)
		{
			onHousesDone(!houses.empty(), houses, groupsByHouse, "");
		}
		return;
	}

	if (kind == "schedule")
	{
		std::string finishedAddrId = pendingProfile.id;
		activeTask = TASK_NONE;
		bool hasData = (msg.contains("fact") && msg["fact"].is_object()) || (msg.contains("ajax") && msg["ajax"].is_object());
		if (!hasData)
		{
			emitStatus("error", u8"Не вдалося знайти дані графіка на сторінці ДТЕК.");
			if (onScheduleDone)
			{
				onScheduleDone(finishedAddrId, false, "", u8"Не вдалося знайти дані графіка на сторінці ДТЕК.");
			}
			return;
		}
		emitStatus("ready", "");
		if (onScheduleDone)
		{
			onScheduleDone(finishedAddrId, true, msg.dump(), "");
		}
	}
}

void DtekFetcher::probeVerificationOrOffline()
{
	if (!webview || !waitingForPage || activeTask == TASK_NONE || verificationProbePending)
	{
		return;
	}
	verificationProbePending = true;

	static const char* PROBE_JS = R"JS(
(function() {
  try {
    if (typeof navigator !== 'undefined' && navigator.onLine === false) return 'offline';
    var href = String(window.location.href || '');
    if (!href || href === 'about:blank' || href.indexOf('chrome-error://') === 0 || href.indexOf('edge://') === 0 || href.indexOf('http') !== 0) {
      return 'offline';
    }
    var bodyText = (document.body && document.body.innerText) ? document.body.innerText.trim() : '';
    var htmlLen = (document.documentElement && document.documentElement.innerHTML) ? document.documentElement.innerHTML.length : 0;
    if (bodyText.length === 0 && htmlLen < 400) {
      return 'empty';
    }
    return 'challenge';
  } catch (e) {
    return 'offline';
  }
})();
)JS";

	std::wstring wJs = ScheduleProcessor::utf8ToWide(PROBE_JS);
	auto* handler = new ExecScriptHandler([this](HRESULT hr, LPCWSTR result) -> HRESULT
	{
		verificationProbePending = false;
		if (!waitingForPage || activeTask == TASK_NONE)
		{
			return S_OK;
		}
		std::wstring res = (SUCCEEDED(hr) && result) ? std::wstring(result) : L"";
		if (res == L"\"challenge\"")
		{
			verificationShown = true;
			blockHeavyAssets = false;
			helperVisible = true;
			emitStatus("verification", u8"Сайт ДТЕК запросив перевірку. Пройдіть її у відкритому вікні — дані зчитаються автоматично.");
			if (helperHwnd)
			{
				ShowWindow(helperHwnd, SW_SHOW);
				SetForegroundWindow(helperHwnd);
			}
			if (webview)
			{
				webview->Reload();
			}
		}
		else
		{
			// Offline, DNS failure, or blank/error page — never pop up an empty window!
			finishTaskWithError(u8"Немає підключення до інтернету або сайт ДТЕК не відповідає.");
		}
		return S_OK;
	});
	webview->ExecuteScript(wJs.c_str(), handler);
	handler->Release();
}

void DtekFetcher::tick()
{
	ULONGLONG now = GetTickCount64();

	// Scheduled auto-retry for address directory (up to 5 total attempts)
	if (directoryRetryAtTick > 0 && activeTask == TASK_NONE && now >= directoryRetryAtTick)
	{
		directoryRetryAtTick = 0;
		pendingRegionId = directoryRetryRegionId;
		pendingForceReload = true;
		activeTask = TASK_DIRECTORY;
		lastActivityTick = now;
		if (!ready)
		{
			ensureWebView();
		}
		else
		{
			startPendingTask();
		}
		return;
	}

	if (waitingForPage && activeTask != TASK_NONE)
	{
		if (now - lastPollTick >= 250)
		{
			lastPollTick = now;
			pollPageReady();
		}
		if (!verificationShown && !verificationProbePending && (now - taskStartTick) > 12000ULL)
		{
			probeVerificationOrOffline();
		}
		if (verificationShown && (now - taskStartTick) > 180000ULL)
		{
			finishTaskWithError(u8"Час очікування завантаження сайту ДТЕК вичерпано.");
		}
	}
	else if (waitingForScriptResult && activeTask != TASK_NONE)
	{
		if ((now - taskStartTick) > 25000ULL)
		{
			finishTaskWithError(u8"Таймаут запиту до сайту ДТЕК.");
		}
	}

	// RAM saver: release WebView2 completely after 25s of idle so background RAM stays ~15-20 MB!
	if (ready && activeTask == TASK_NONE && !helperVisible && !keepAliveForModal)
	{
		if (lastActivityTick > 0 && (now - lastActivityTick) > 25000ULL)
		{
			releaseIdleWebView();
		}
	}
}
