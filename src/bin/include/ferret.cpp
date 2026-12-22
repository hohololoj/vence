#include "win_prelude.h"
#include <windows.h>
#include <shlobj_core.h>
#include <ole2.h>
#include <WebView2.h>
#include <wchar.h>

#include "ferret.hpp"
#include "../api.hpp"

#pragma comment(lib, "gdi32.lib")

#define DW_WEBVIEW_WINDOW_STYLE ( WS_CLIPSIBLINGS | WS_OVERLAPPEDWINDOW ) //WS_OVERLAPPEDWINDOW WS_POPUPWINDOW
#define MAX_HTML_FILE_PATH_LENGTH 1024

static const DWORD ExStyle = WS_EX_APPWINDOW | WS_EX_CONTROLPARENT | WS_EX_NOREDIRECTIONBITMAP;

static void LogMessageBox(wchar_t* message, wchar_t* title){
	MessageBoxW(nullptr, message, title, 0);
}

FerretDropTarget::FerretDropTarget(HWND hwnd, VenceAPI* api) {
	this->hwnd = hwnd;
	this->api = api;
}

HRESULT FerretDropTarget::QueryInterface(REFIID riid, void **ppv) {
	if (riid == IID_IUnknown || riid == IID_IDropTarget) {
		*ppv = this;
		AddRef();
		return S_OK;
	}
	*ppv = nullptr;
	return E_NOINTERFACE;
}

ULONG FerretDropTarget::AddRef() { return ++refCount; }
ULONG FerretDropTarget::Release() {
	ULONG c = --refCount;
	if (!c)
		delete this;
	return c;
}

HRESULT FerretDropTarget::DragEnter(IDataObject *d, DWORD, POINTL pt, DWORD *eff) {
	FORMATETC fmt = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
	if (d->QueryGetData(&fmt) == S_OK) {
		*eff = DROPEFFECT_COPY;
		if (this->api) {
			this->api->onDragEnter();
		}
	} else {
		*eff = DROPEFFECT_NONE;
	}
	return S_OK;
}

HRESULT FerretDropTarget::DragOver(DWORD, POINTL pt, DWORD *eff) {
	*eff = DROPEFFECT_COPY;
	return S_OK;
}

HRESULT FerretDropTarget::DragLeave() {
	if (this->api){
		this->api->onDragLeave();
	}
	else{
		MessageBoxW(NULL, L"VenceAPI instance not provided", L"init error", MB_OK | MB_ICONERROR);
		exit(1);
	}
	return S_OK;
}

HRESULT FerretDropTarget::Drop(IDataObject *d, DWORD, POINTL, DWORD *eff) {
	if (eff) {
		*eff = DROPEFFECT_COPY;
	}
	if (!d) {
		return E_INVALIDARG;
	}

	FORMATETC fmt = {CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
	STGMEDIUM stg = {};
	if (d->GetData(&fmt, &stg) != S_OK) {
		return S_OK;
	}

	HDROP h = (HDROP)GlobalLock(stg.hGlobal);
	if (h) {
		DROPFILES *df = reinterpret_cast<DROPFILES *>(h);

		if (df->fWide) {
			const WCHAR *paths = (const WCHAR *)((BYTE *)h + df->pFiles);
			this->api->onFileDropW(paths);
		} else {
			const char *paths = (const char *)((BYTE *)h + df->pFiles);
			this->api->onFileDropA(paths);
		}

		GlobalUnlock(stg.hGlobal);
	}
	ReleaseStgMedium(&stg);

	return S_OK;
}

class AsyncWVCoreCOMHandler :public ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler{

	private:
	HRESULT* result;
	HANDLE evt;
	ULONG refCount;
	ICoreWebView2Environment** envOut;

	public: 
	AsyncWVCoreCOMHandler(HRESULT* result, HANDLE evt, ICoreWebView2Environment** envOut){
		this->result = result;
		this->evt = evt;
		this->refCount = 1;
		this->envOut = envOut;
	}


	// ----- IUnknown (boilerplate) -----
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
    	if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler) {
    	    *ppv = this;
    	    AddRef();
    	    return S_OK;
    	}
    	*ppv = nullptr;
    	return E_NOINTERFACE;
	}

    ULONG STDMETHODCALLTYPE AddRef() override {
        return ++refCount;
    }

    ULONG STDMETHODCALLTYPE Release() override {
        ULONG count = --refCount;
        if (count == 0) delete this;
        return count;
    }
	// ----- IUnknown (boilerplate) -----


	HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Environment* env) override{
		*result = hr;
		if(SUCCEEDED(hr) && env){
			*envOut = env;
			(*envOut)->AddRef();
		}
		SetEvent(evt);
		return S_OK;
	}
	
	~AsyncWVCoreCOMHandler(){}
};

class WVControllerHandler :public ICoreWebView2CreateCoreWebView2ControllerCompletedHandler{
	private:
    HRESULT* result;
    HANDLE evt;
    ICoreWebView2Controller** controllerOut;
    ULONG refCount;

public:
    WVControllerHandler(HRESULT* res, HANDLE e, ICoreWebView2Controller** ctrl){
		this->result = res;
		this->evt = e;
		this->controllerOut = ctrl;
		this->refCount = 1;
	}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (riid == IID_IUnknown || riid == IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler) {
            *ppv = this;
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refCount; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG count = --refCount;
        if (count == 0) delete this;
        return count;
    }

    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Controller* ctrl) override {
        *result = hr;
        if (SUCCEEDED(hr) && ctrl) {
            *controllerOut = ctrl;
            (*controllerOut)->AddRef();
        }
        SetEvent(evt);
        return S_OK;
    }
};

// class FerretHost

FerretHost::FerretHost(HWND hwnd){
	this->hwnd = hwnd;
    this->refCount = 1;
	this->methodsCount = 0;
}

void FerretHost::Bind(const wchar_t* methodName, MethodCB methodCB){
	if (methodIds.find(methodName) != methodIds.end()) {
        MessageBoxW(nullptr, methodName, L"Method already bound", 0);
		exit(1);
        return;
    }
    int id = ++methodsCount;
    methodIds.emplace(methodName, id);
    methods.emplace(id, methodCB);
}

HRESULT STDMETHODCALLTYPE FerretHost::GetIDsOfNames(REFIID, LPOLESTR* names, UINT count, LCID, DISPID* dispId) {
    if (!names || !dispId || count == 0) return E_INVALIDARG;

    auto it = methodIds.find(names[0]);

    if (it == methodIds.end()) return DISP_E_UNKNOWNNAME;
    *dispId = it->second;
	
    return S_OK;
}

HRESULT STDMETHODCALLTYPE FerretHost::Invoke(DISPID dispId, REFIID, LCID, WORD flags, DISPPARAMS* params, VARIANT* result, EXCEPINFO*, UINT*){
    // Method Call
    auto it = methods.find((int)dispId);

    if (it == methods.end()) return DISP_E_MEMBERNOTFOUND;
	
    if (flags & DISPATCH_METHOD) {
        return it->second(flags, params, result); // MethodCB возвращает HRESULT
    }

	// Property Get
    if (flags & DISPATCH_PROPERTYGET) {
		return DISP_E_MEMBERNOTFOUND;
    }

    return DISP_E_MEMBERNOTFOUND;
}

// class Ferret

ATOM Ferret::RegisterClassName(WVWindowParams &winparams) {

	WNDCLASSEXW windowClassStruct = {
		sizeof(WNDCLASSEXW), // UINT cbSize;
		/* Win 3.x */
		0,								// UINT style;
		winparams.ServeFunction,		// WNDPROC lpfnWndProc;
		0,								// int         cbClsExtra;
		0,								// int         cbWndExtra;
		winparams.hInstance,			// HINSTANCE   hInstance;
		NULL,							// HICON       hIcon;
		LoadCursor(nullptr, IDC_ARROW), // HCURSOR     hCursor;
		(HBRUSH)(COLOR_WINDOW + 1),		// HBRUSH      hbrBackground;
		NULL,							// LPCWSTR     lpszMenuName;
		winparams.className,			// LPCWSTR     lpszClassName;
		/* Win 4.0 */
		NULL // HICON       hIconSm;
	};

	return RegisterClassExW(&windowClassStruct);
}

HWND Ferret::CreateBaseEmptyWindow(WVWindowParams& winparams){
	return CreateWindowExW(
    	ExStyle,
    	winparams.className,
    	winparams.title,
    	DW_WEBVIEW_WINDOW_STYLE,
    	winparams.x,
    	winparams.y,
    	winparams.width,
    	winparams.height,
    	NULL,
    	NULL,
    	winparams.hInstance,
    	NULL
	);
}

void Ferret::Crash(const WCHAR* title, const WCHAR* message) {
	MessageBoxW(NULL, message, title, MB_OK | MB_ICONERROR);
	exit(1);
}

BOOL Ferret::CreateWVWindow(WVWindowParams& winparams, VenceAPI* api){

	this->registeredWindowClass = this->RegisterClassName(winparams);
	if(!this->registeredWindowClass){
		this->Crash(L"Something went wrong", L"Couldn't register class");
	}

	this->window = this->CreateBaseEmptyWindow(winparams);
	if(!this->window){
		this->Crash(L"Something went wrong", L"Couldn't create window");
	}
	
	ICoreWebView2EnvironmentOptions* options = nullptr;
	CoCreateInstance(__uuidof(ICoreWebView2EnvironmentOptions), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&options));
	if (options) {
		options->put_AdditionalBrowserArguments(L"--enable-features=LowLatencyVideoRendering,D3D11VideoDecoder,CanvasOopRasterization");
	}

	HANDLE evt = CreateEventW(nullptr, FALSE, 0, nullptr);
	HRESULT result = CreateCoreWebView2EnvironmentWithOptions(
		nullptr,  // PCWSTR browserExecutableFolder,
		L"",      // PCWSTR userDataFolder,
		options,  // ICoreWebView2EnvironmentOptions* environmentOptions,
		new AsyncWVCoreCOMHandler(&result, evt, &this->env)// ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler* environmentCreatedHandler
	);
	if(FAILED(result)){
		CloseHandle(evt);
		return FALSE;
	}

	WaitForSingleObject(evt, INFINITE);
	CloseHandle(evt);

	if(FAILED(result) || !this->env){
		return FALSE;
	}

	evt = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	result = this->env->CreateCoreWebView2Controller(
		this->window,
		new WVControllerHandler(&result, evt, &this->controller)
	);
	
	if(FAILED(result)){
		CloseHandle(evt);
		return FALSE;
	}

	MSG msg;
	while (MsgWaitForMultipleObjects(1, &evt, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
	   while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
	       TranslateMessage(&msg);
	       DispatchMessage(&msg);
	   }
	}
	CloseHandle(evt);

	if (FAILED(result) || !this->controller) {
        return FALSE;
    }

	this->controller->get_CoreWebView2((ICoreWebView2**)&this->webview);
    if (!this->webview) {
        return FALSE;
    }
	
	ShowWindow(this->window, SW_SHOWMAXIMIZED);

	RECT rect;
	GetClientRect(this->window, &rect);
	this->controller->put_IsVisible(TRUE);
	this->controller->put_Bounds(rect);
	this->webview->Reload();
	
	UpdateWindow(this->window);

	return TRUE;
}

void Ferret::OpenURL(std::wstring url){
	this->webview->Navigate(url.c_str());
}

void Ferret::UpdateOverlayRect(){
	RECT rect;
    GetClientRect(this->window, &rect);
    POINT topLeft = { rect.left, rect.top };
    ClientToScreen(this->window, &topLeft);
    int w = rect.right - rect.left;
    int h = rect.bottom - rect.top;
	SetWindowPos(this->dragOverlay, HWND_TOPMOST, topLeft.x, topLeft.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void Ferret::CreateOverlay(VenceAPI* api){
	if(this->dragOverlay){
		this->Crash(L"Оверлей уже существует", L"Ошибка инициализации");
		return;
	}

	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = DefWindowProcW;
	wc.hInstance = GetModuleHandleW(nullptr);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszClassName = L"FerretOverlayClass";
	RegisterClassExW(&wc);

	this->dragOverlay = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
		L"FerretOverlayClass",
		nullptr,
		WS_POPUP,
		100,
		100,
		400,
		300,
		NULL,
		nullptr,
		GetModuleHandleW(nullptr),
		nullptr
	);

	if (!this->dragOverlay) {
        this->Crash(L"Overlay", L"Couldn't create overlay window");
    }

	SetLayeredWindowAttributes(this->dragOverlay, 0, 1, LWA_ALPHA);

	this->ferretDrop = new FerretDropTarget(this->dragOverlay, api);
    HRESULT hr = RegisterDragDrop(this->dragOverlay, this->ferretDrop);
    if (FAILED(hr)) {
        wchar_t buf[128];
        swprintf(buf, 128, L"RegisterDragDrop overlay failed: 0x%08X", hr);
        this->Crash(L"Overlay", buf);
    }
	this->HideOverlay();
}
void Ferret::ShowOverlay() {
    if (!this->dragOverlay) return;
	this->UpdateOverlayRect();
    ShowWindow(this->dragOverlay, SW_SHOWNOACTIVATE);
    SetWindowPos(
		this->dragOverlay,
		HWND_TOPMOST,
		0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW
	);
}

void Ferret::HideOverlay() {
    if (!this->dragOverlay) return;
    ShowWindow(this->dragOverlay, SW_HIDE);
}
HWND Ferret::GetOverlay(){
	return this->dragOverlay;
}

HWND Ferret::GetHWND(){
	return this->window;
}

FerretHost* Ferret::CreateFerretHost(){
	this->host = new FerretHost(this->window);
	if(this->host != nullptr){
		VARIANT v;
		VariantInit(&v);
		v.vt = VT_DISPATCH;
		v.pdispVal = this->host;
		HRESULT hr = this->webview->AddHostObjectToScript(L"ferret", &v);
		if (FAILED(hr)) {
			this->Crash(L"Host object error", L"AddHostObjectToScript failed");
		}
		VariantClear(&v);
	}
	else{
		this->Crash(L"Ошибка", L"FerretHost == NULL");
	}
	return this->host;
}

FerretVariantHandler* Ferret::GetFVariantHandler(){
	return this->fVariant;
}

Ferret::Ferret(){
	this->webview = nullptr;
	this->env = nullptr;
	this->controller = nullptr;
	this->host = nullptr;
	this->fVariant = new FerretVariantHandler();
	OleInitialize(nullptr);
};
Ferret::~Ferret(){
	OleUninitialize();
};