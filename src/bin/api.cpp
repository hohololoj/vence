#include "win_prelude.h"
#include "api.hpp"
#include "ferret.hpp"
#include "db.hpp"
#include "loader.hpp"
#include "returnCodes.hpp"
#include "HTTPLoader.hpp"
#include "vence.version.hpp"
#include <thread>
#include <atomic>
#pragma warning(push)
#pragma warning(disable: 4996)
#pragma warning(disable: 5054)
#include <rapidjson/document.h>
#include <rapidjson/error/en.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#pragma warning(pop)

static bool dragActive = false;
static bool stop_preload = false;
bool track_upload = true;
Ferret* Gferret = NULL;
VenceDB* Gdb = NULL;
VenceAPI* Gapi = NULL;
VenceLoader* Gloader = NULL;

static INT64 lastPercents = -1;
static UINT64 lastTick = 0;
static UINT64 totalDownloaded = 0;
static INT64 speed = 0;
static UINT64 lastDownloaded = 0;

static DWORD g_uiThreadId = 0;
static HWND g_hMainWnd = NULL;

std::atomic<bool> ffmpeg_downloading = false;
std::atomic<bool> ffmpeg_cancelled = false;
std::atomic<bool> ytdlp_downloading = false;
std::atomic<bool> ytdlp_cancelled = false;
std::atomic<bool> ytdlp_proc_working = false;

VenceAPI::VenceAPI(){
	Gapi = this;
	g_uiThreadId = GetCurrentThreadId();
};
VenceAPI::~VenceAPI(){};

void dpdtows(DOUBLE dNum, WCHAR* ws10buf){
	INT64 iNum = (INT64)(dNum*10);

	WCHAR lBuf[10] = {0};
	
	lBuf[9] = L'\0';
	lBuf[8] = L'0' + (WCHAR)(iNum % 10);
	iNum /= 10;
	lBuf[7] = L'.';

	int idx = 6;
	int sIdx = 0;

	while(true && idx >= 0){
		lBuf[idx] = (WCHAR)(L'0' + iNum%10);
		iNum /= 10;
		idx--;
	}

	while(lBuf[sIdx] == L'0' && sIdx < 6){sIdx++;}

	memcpy(ws10buf, lBuf+sIdx, (10-sIdx)*sizeof(WCHAR));
}

//Форсирует подгрузку загрузок из БД (для изменения статуса)
void VenceAPI::orderUpdateUploads(){
	this->postMessageJSON(L"{\"event\": \"updateUploadsOrder\"}");
}
void VenceAPI::sendVenceCode(int code){
	std::wstring message = L"{\"event\": \"error\", \"errCode\": " + std::to_wstring(code) + L" }";
	this->postMessageJSON(message.c_str());
}
void VenceAPI::postMessageJSON(const WCHAR* message){
	if(!message){return;}

	if (GetCurrentThreadId() != g_uiThreadId) {
        std::wstring* msgCopy = new std::wstring(message);
        if (!PostMessageW(g_hMainWnd, WM_APP_POST_JSON, 0, reinterpret_cast<LPARAM>(msgCopy))) {
            delete msgCopy;
        }
        return;
    }

	HRESULT hres = Gferret->webview->PostWebMessageAsJson(message);
	if(hres != S_OK){
		std::wstring err = L"Не удается отправить сообщение " + std::to_wstring(hres);
		Gferret->Crash(L"Ошибка", err.c_str());
	}
}

void VenceAPI::onDragEnter(){

}
void VenceAPI::onDragLeave(){
	dragActive = false;
	Gferret->HideOverlay();
	this->postMessageJSON(L"{\"event\": \"dragLeave\"}");
}
void VenceAPI::onFileDropW(const WCHAR* paths){
	dragActive = false;
	Gferret->HideOverlay();
	this->postMessageJSON(L"{\"event\": \"drop\"}");
	this->loader->handleFilesDropW(paths);
}
void VenceAPI::onFileDropA(const char* paths){
	dragActive = false;
	Gferret->HideOverlay();
	this->postMessageJSON(L"{\"event\": \"drop\"}");
	this->loader->handleFilesDropA(paths);
}

void onIntegrationDownloadProgress(INT64 downloaded, INT64 total, int integrationCode){
	UINT64 tick = GetTickCount64();
	if (lastTick == 0) { lastTick = tick; }
	UINT64 dif = tick - lastTick;
	if (dif >= 500) {
		speed = 1000 * (downloaded - lastDownloaded) / (dif);
		lastTick = tick;
		lastDownloaded = downloaded;
	}

	DOUBLE cDownloaded = (DOUBLE)(downloaded/1000000);
	DOUBLE cTotal = (DOUBLE)(total/1000000);
	WCHAR cDownloadedStr[10];
	WCHAR cTotalStr[10];

	dpdtows(cDownloaded, cDownloadedStr);
	dpdtows(cTotal, cTotalStr);

	INT64 percents = (downloaded) * 100 / total;
	if (percents == lastPercents) { return; }
	std::wstring json;
	json.reserve(256);
	json += L"{\"event\": \"updateIntegrationLoadingProgress\", \"integration\": " + std::to_wstring(integrationCode);
	json += L", \"progress_percents\": ";
	json += total > 0 ? std::to_wstring(percents) : L"0";
	json += L",\"cCurrent\": ";
	json += cDownloadedStr;
	json += L", \"cTotal\": ";
	json += cTotalStr;
	if (speed > 1000000) {
		json += L",\"speed\": \"" + std::to_wstring(speed/1000/1000) + L"MB/s\"";
	}
	else {
		json += L",\"speed\": \"" + std::to_wstring(speed/1000) + L"KB/s\"";
	}
	json += L"}";
	if (percents == 100) {
		lastPercents = -1;
		lastTick = 0;
		speed = 0;
	}
	else { lastPercents = percents; }
	Gapi->postMessageJSON(json.c_str());
}

bool onFfmpegDownloadProgress(INT64 downloaded, INT64 total) {
	onIntegrationDownloadProgress(downloaded, total, INTEGRATION_FFMPEG);
	if (ffmpeg_cancelled.load(std::memory_order_relaxed)) {
        return true; 
    }
	return false;
}
bool onYtdlpDownloadProgress(INT64 downloaded, INT64 total){
	onIntegrationDownloadProgress(downloaded, total, INTEGRATION_YTDLP);
	if(ytdlp_cancelled.load(std::memory_order_relaxed)){
		return true;
	}
	return false;
}

HRESULT handleDrag(WORD flags, DISPPARAMS* params, VARIANT* result){
	if(!dragActive){
		dragActive = true;
		Gferret->ShowOverlay();
	}
	return S_OK;
}
HRESULT handleOpenFileDialog(WORD flags, DISPPARAMS* params, VARIANT* result) {
	if (!result) {
		return E_POINTER;
	}
	VariantInit(result);

	if (!Gferret) {
		MessageBoxW(NULL, L"Gferret is NULL", L"error", MB_OK | MB_ICONERROR);
		exit(1);
	}

	HWND hwnd = Gferret->GetHWND();
	if (!IsWindow(hwnd)) {
		Gferret->Crash(L"Error", L"Main HWND is not accessible");
		return E_FAIL;
	}

	IFileOpenDialog* pDlg = NULL;
	HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDlg));
	if (FAILED(hr)) {
		Gferret->Crash(L"Error", L"COM not initialized");
		return hr;
	}

	DWORD o = 0;
	hr = pDlg->GetOptions(&o);
	if (SUCCEEDED(hr)) {
		hr = pDlg->SetOptions(o | FOS_ALLOWMULTISELECT | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR);
	}

	COMDLG_FILTERSPEC filters[] = {
		{ L"Видео", L"*.mp4;*.mkv;*.avi;*.mov;*.webm" },
		{ L"Все файлы", L"*.*" }
	};

	if (SUCCEEDED(hr)) {
		hr = pDlg->SetFileTypes(ARRAYSIZE(filters), filters);
	}
	if (SUCCEEDED(hr)) {
		hr = pDlg->SetFileTypeIndex(1);
	}
	if (SUCCEEDED(hr)) {
		hr = pDlg->SetTitle(L"Выберите видео");
	}

	if (FAILED(hr)) {
		pDlg->Release();
		return hr;
	}

	hr = pDlg->Show(hwnd);
	if (FAILED(hr)) {
		pDlg->Release();

		if (hr == HRESULT_FROM_WIN32(ERROR_CANCELLED)) {
			SAFEARRAYBOUND emptyBound = { 0, 0 };
			SAFEARRAY* psaEmpty = SafeArrayCreate(VT_BSTR, 1, &emptyBound);
			if (!psaEmpty) {
				return E_OUTOFMEMORY;
			}
			result->vt = VT_ARRAY | VT_BSTR;
			result->parray = psaEmpty;
			return S_OK;
		}

		return hr;
	}

	IShellItemArray* pArr = NULL;
	hr = pDlg->GetResults(&pArr);
	pDlg->Release();

	if (FAILED(hr)) {
		return hr;
	}

	DWORD cTransferredFiles = 0;
	hr = pArr->GetCount(&cTransferredFiles);
	if (FAILED(hr)) {
		pArr->Release();
		return hr;
	}

	SAFEARRAYBOUND bound = { cTransferredFiles, 0 };
	SAFEARRAY* psa = SafeArrayCreate(VT_BSTR, 1, &bound);
	if (!psa) {
		pArr->Release();
		return E_OUTOFMEMORY;
	}

	if (cTransferredFiles > 0) {
		BSTR* pData = NULL;
		hr = SafeArrayAccessData(psa, (void**)&pData);
		if (FAILED(hr)) {
			SafeArrayDestroy(psa);
			pArr->Release();
			return hr;
		}

		ULONG cWrittenFiles = 0;
		for (DWORD i = 0; i < cTransferredFiles; i++) {
			IShellItem* pItem = NULL;
			if (FAILED(pArr->GetItemAt(i, &pItem))) {
				continue;
			}

			WCHAR* path = NULL;
			if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
				BSTR bstr = SysAllocString(path);
				CoTaskMemFree(path);

				if (!bstr) {
					SafeArrayUnaccessData(psa);
					SafeArrayDestroy(psa);
					pItem->Release();
					pArr->Release();
					return E_OUTOFMEMORY;
				}

				pData[cWrittenFiles++] = bstr;
			}
			pItem->Release();
		}

		SafeArrayUnaccessData(psa);

		if (cWrittenFiles < cTransferredFiles) {
			SAFEARRAYBOUND newBound = { cWrittenFiles, 0 };
			hr = SafeArrayRedim(psa, &newBound);
			if (FAILED(hr)) {
				SafeArrayDestroy(psa);
				pArr->Release();
				return hr;
			}
		}
	}

	pArr->Release();

	result->vt = VT_ARRAY | VT_BSTR;
	result->parray = psa;
	return S_OK;
}
HRESULT setTrackUpload(WORD flags, DISPPARAMS* params, VARIANT* result){
	if(params->cArgs != 1){
		return E_INVALIDARG;
	}
	VARIANTARG& v = params->rgvarg[0];
	if(v.vt != VT_BOOL){
		return E_INVALIDARG;
	}
	bool isTrue = v.boolVal == VARIANT_TRUE;
	Gloader->setTrackUpload(isTrue);
}

HRESULT downloadVideosFromUrls(WORD flags, DISPPARAMS* params, VARIANT* result){
	if(params->cArgs == 0 || params->rgvarg[0].vt != VT_BSTR){
		result->vt = VT_INT;
		result->intVal = VENCE_BAD_INPUT;
		return S_OK;
	}

	BSTR urls = params->rgvarg[0].bstrVal;
	UINT urlsLen = SysStringLen(urls);

	ReturnCodes rc = Gloader->handleInputURLs(urls, urlsLen);
	
	result->vt = VT_INT;
	result->intVal = rc;
	return S_OK;
}
HRESULT downloadVideosFromPaths(WORD flags, DISPPARAMS* params, VARIANT* result){
	if(params->cArgs == 0 || params->rgvarg[0].vt != VT_BSTR){
		result->vt = VT_INT;
		result->intVal = VENCE_BAD_INPUT;
		return S_OK;
	}

	BSTR urls = params->rgvarg[0].bstrVal;
	UINT urlsLen = SysStringLen(urls);
	
	ReturnCodes rc = Gloader->handleInputPaths(urls, urlsLen);
	
	result->vt = VT_INT;
	result->intVal = rc;
	return S_OK;
}

HRESULT downloadFfmpeg(WORD flags, DISPPARAMS *params, VARIANT *result){
	if(ffmpeg_downloading.exchange(true)){
		return S_OK;
	}
	std::thread(
		[](){
			ffmpeg_downloading = true;
			ffmpeg_cancelled = false;
			downloadFfmpegWorker();
			ffmpeg_downloading = false;
		}
	).detach();

	return S_OK;
}
void downloadFfmpegWorker() {
	std::wstring appName = L"Vence/";
	appName += VENCE_VERSION_W;

	HTTPLoader loader;
	ReturnCodes status = loader.createSession(appName.c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.createConnection(L"github.com");
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.specifyURL(L"/BtbN/FFmpeg-Builds/releases.atom", L"GET");
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.sendRequest();
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	char version[11];

	status = loader.loadVersionResponse(version);
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	loader.resetSession();

	status = loader.createConnection(L"github.com");
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.specifyURL(L"/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip", L"GET");
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.sendRequest();
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.loadResponse();
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	INT64 totalSize = loader.getContentSize();

	std::wstring folderPath = cwd;
	folderPath += L"integrations";
	if(!dirExists(folderPath.c_str())){
		if(!CreateDirectoryW(folderPath.c_str(), NULL)){
			Gapi->sendVenceCode(VENCE_COULDNT_CREATE_FOLDER);
			Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
			return;
		}
	}
	folderPath +=  L"\\ffmpeg\\";
	if(!dirExists(folderPath.c_str())){
		if(!CreateDirectoryW(folderPath.c_str(), NULL)){
			Gapi->sendVenceCode(VENCE_COULDNT_CREATE_FOLDER);
			Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
			return;
		}
	}

	status = loader.loadInFile((WCHAR*)(folderPath + L"ffmpeg.zip").c_str(), totalSize, onFfmpegDownloadProgress);
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}
	if(ffmpeg_cancelled.load(std::memory_order_relaxed)){
		return;
	}

	status = loader.extractArchiveToParentFolder(folderPath, L"ffmpeg.zip");
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.moveFileW(
		(folderPath + L"bin\\ffmpeg.exe").c_str(),
		(folderPath + L"ffmpeg.exe").c_str()
	);
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}
	status = loader.moveFileW(
		(folderPath + L"bin\\ffprobe.exe").c_str(),
		(folderPath + L"ffprobe.exe").c_str()
	);
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.deleteFolderWithData((folderPath + L"bin\\").c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.deleteFolderWithData((folderPath + L"doc\\").c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.deleteFolderWithData((folderPath + L"presets\\").c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.deleteFolderWithData((folderPath + L"ffmpeg.zip").c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.deleteFolderWithData((folderPath + L"LICENSE.txt").c_str());
	if (status != VENCE_OK) {
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	status = loader.writeVersionFile(folderPath, version);
	if (status != VENCE_OK) {
		loader.deleteFolderWithData(folderPath.c_str());
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": false}");
		return;
	}

	Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 1, \"status\": true}");
	return;
}
HRESULT deleteFfmpeg(WORD flags, DISPPARAMS* params, VARIANT* result){
	std::wstring path = cwd;
	path += L"integrations\\ffmpeg";
	path.push_back(L'\0');

	SHFILEOPSTRUCTW fop = {};
	fop.wFunc = FO_DELETE;
	fop.pFrom = path.c_str();
	fop.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
	int resCode = SHFileOperationW(&fop);

	if(resCode != 0){
		std::wstring out = L"Shell file operation error, errCode: " + std::to_wstring(resCode);
		OutputDebugStringW(out.c_str());
		Gapi->sendVenceCode(VENCE_COULDNT_DELETE_FOLDER);
		return S_OK;
	}
	return S_OK;
}
HRESULT cancelFfmpeg(WORD flags, DISPPARAMS* params, VARIANT* result){
	ffmpeg_cancelled.store(true);
	return S_OK;
}
HRESULT downloadYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result){

	if(ytdlp_downloading.exchange(true)){
		return S_OK;
	}
	std::thread(
		[](){
			ytdlp_downloading = true;
			ytdlp_cancelled = false;
			downloadYtdlpWorker();
			ytdlp_downloading = false;
		}
	).detach();

	return S_OK;
}
void downloadYtdlpWorker(){
	std::wstring appName = L"Vence/";
	appName += VENCE_VERSION_W;

	HTTPLoader loader;
	ReturnCodes status = loader.createSession(appName.c_str());
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.createConnection(L"github.com");
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.specifyURL(L"/yt-dlp/yt-dlp/releases.atom", L"GET");
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.sendRequest();
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	char version[11];

	status = loader.loadVersionResponse(version);
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	loader.resetSession();

	status = loader.createConnection(L"github.com");
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.specifyURL(L"/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe", L"GET");
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.sendRequest();
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.loadResponse();
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	INT64 totalSize = loader.getContentSize();

	std::wstring folderPath = cwd;
	folderPath += L"integrations\\";
	if(!dirExists(folderPath.c_str())){
		if(!CreateDirectoryW(folderPath.c_str(), NULL)){
			Gapi->sendVenceCode(VENCE_COULDNT_CREATE_FOLDER);
			Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
			return;
		}
	}
	folderPath += L"ytdlp\\";
	if(!dirExists(folderPath.c_str())){
		if(!CreateDirectoryW(folderPath.c_str(), NULL)){
			Gapi->sendVenceCode(VENCE_COULDNT_CREATE_FOLDER);
			Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
			return;
		}
	}

	status = loader.loadInFile((WCHAR*)(folderPath + L"ytdlp.exe").c_str(), totalSize, onYtdlpDownloadProgress);
	if(status != VENCE_OK){
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	if(ytdlp_cancelled.exchange(true)){
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	status = loader.writeVersionFile(folderPath, version);
	if(status != VENCE_OK){
		loader.deleteFolderWithData(folderPath);
		Gapi->sendVenceCode(status);
		Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": false}");
		return;
	}

	Gapi->postMessageJSON(L"{\"event\": \"onIntegrationLoaded\", \"integration\": 2, \"status\": true}");
	return;
}
HRESULT deleteYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result){
	std::wstring path = cwd;
	path += L"integrations\\ytdlp";
	path.push_back(L'\0');

	SHFILEOPSTRUCTW fop = {};
	fop.wFunc = FO_DELETE;
	fop.pFrom = path.c_str();
	fop.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
	int resCode = SHFileOperationW(&fop);

	if(resCode != 0){
		std::wstring out = L"Shell file operation error, errCode: " + std::to_wstring(resCode);
		OutputDebugStringW(out.c_str());
		Gapi->sendVenceCode(VENCE_COULDNT_DELETE_FOLDER);
		return S_OK;
	}
	return S_OK;
}
HRESULT cancelYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result){
	ytdlp_cancelled.store(true);
	return S_OK;
}
HRESULT downloadWhisper(WORD flags, DISPPARAMS* params, VARIANT* result){
	return S_OK;
}

ReturnCodes VenceAPI::fillIntegrations(Integrations* integrationsInfo){

	integrationsInfo->ffmpeg_state = INTEGRATION_NOT_INSTALLED;
	integrationsInfo->ytdlp_state = INTEGRATION_NOT_INSTALLED;
	integrationsInfo->whisper_state = INTEGRATION_NOT_INSTALLED;
	integrationsInfo->ffmpeg_version[0] = '\0';
	integrationsInfo->ytdlp_version[0] = '\0';
	integrationsInfo->whisper_version[0] = '\0';

	std::wstring path = cwd;
	path += L"integrations";

	if(!dirExists(path)){
		return VENCE_OK;
	}

	std::wstring integrationFolderPath;
	HANDLE hFile = INVALID_HANDLE_VALUE;
	
	integrationFolderPath = path + L"\\ffmpeg";
	if(
		dirExists(integrationFolderPath) &&
		fileExists(integrationFolderPath + L"\\ffmpeg.exe") &&
		fileExists(integrationFolderPath + L"\\ffprobe.exe") &&
		fileExists(integrationFolderPath + L"\\version")
	){	
		integrationFolderPath += L"\\version";
		hFile = CreateFileW(
			integrationFolderPath.c_str(),
			GENERIC_READ,
			FILE_SHARE_READ,
			NULL,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			NULL
		);

		if(hFile != INVALID_HANDLE_VALUE){
			DWORD bRead = 0;
			if(ReadFile(hFile, integrationsInfo->ffmpeg_version, INTEGRATION_VERSION_MAX_CHARS-1, &bRead, NULL) && bRead != 0){
				integrationsInfo->ffmpeg_version[bRead] = '\0';
				integrationsInfo->ffmpeg_state = INTEGRATION_INSTALLED;
				CloseHandle(hFile);
				hFile = INVALID_HANDLE_VALUE;
			}
		}
	}
	if(hFile != INVALID_HANDLE_VALUE){CloseHandle(hFile);}

	integrationFolderPath = path + L"\\ytdlp";
	if(
		dirExists(integrationFolderPath) &&
		fileExists(integrationFolderPath + L"\\ytdlp.exe") &&
		fileExists(integrationFolderPath + L"\\version")
	){
		integrationFolderPath += L"\\version";
		hFile = CreateFileW(
			integrationFolderPath.c_str(),
			GENERIC_READ,
			FILE_SHARE_READ,
			NULL,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			NULL
		);

		if(hFile != INVALID_HANDLE_VALUE){
			DWORD bRead = 0;
			if(ReadFile(hFile, integrationsInfo->ytdlp_version, INTEGRATION_VERSION_MAX_CHARS-1, &bRead, NULL) && bRead != 0){
				integrationsInfo->ytdlp_version[bRead] = '\0';
				integrationsInfo->ytdlp_state = INTEGRATION_INSTALLED;
				CloseHandle(hFile);
				hFile = INVALID_HANDLE_VALUE;
			}
		}
	}
	if(hFile != INVALID_HANDLE_VALUE){CloseHandle(hFile);}

	integrationFolderPath = path + L"\\whisper";
	if(
		dirExists(integrationFolderPath) &&
		fileExists(integrationFolderPath + L"\\whisper-cli.exe") &&
		fileExists(integrationFolderPath + L"\\version")
	){
		integrationFolderPath += L"\\version";
		hFile = CreateFileW(
			integrationFolderPath.c_str(),
			GENERIC_READ,
			FILE_SHARE_READ,
			NULL,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_NORMAL,
			NULL
		);

		if(hFile != INVALID_HANDLE_VALUE){
			DWORD bRead = 0;
			if(ReadFile(hFile, integrationsInfo->whisper_version, INTEGRATION_VERSION_MAX_CHARS-1, &bRead, NULL) && bRead != 0){
				integrationsInfo->whisper_version[bRead] = '\0';
				integrationsInfo->whisper_state = INTEGRATION_INSTALLED;
				CloseHandle(hFile);
				hFile = INVALID_HANDLE_VALUE;
			}
		}
	}
	if(hFile != INVALID_HANDLE_VALUE){CloseHandle(hFile);}
	
	return VENCE_OK;
}

bool VenceAPI::bind(FerretHost *ferretHost, Ferret *ferret) {
	Gferret = ferret;
	ferretHost->Bind(L"handleDrag", handleDrag);
	ferretHost->Bind(L"openFileDialog", handleOpenFileDialog);
	ferretHost->Bind(L"setTrackUpload", setTrackUpload);
	ferretHost->Bind(L"downloadFfmpeg", downloadFfmpeg);
	ferretHost->Bind(L"deleteFfmpeg", deleteFfmpeg);
	ferretHost->Bind(L"cancelFfmpeg", cancelFfmpeg);
	ferretHost->Bind(L"downloadYtdlp", downloadYtdlp);
	ferretHost->Bind(L"deleteYtdlp", deleteYtdlp);
	ferretHost->Bind(L"cancelYtdlp", cancelYtdlp);
	ferretHost->Bind(L"downloadVideosFromUrls", downloadVideosFromUrls);
	ferretHost->Bind(L"downloadVideosFromPaths", downloadVideosFromPaths);
	return true;
}

void VenceAPI::setLoaderPtr(VenceLoader* loader){
	this->loader = loader;
	Gloader = loader;
}
void VenceAPI::setMainHWND(HWND hwnd){
	g_hMainWnd = hwnd;
}
void VenceAPI::setGdb(VenceDB* db){
	Gdb = db;
}
bool VenceAPI::init(){
	
	return true;
}