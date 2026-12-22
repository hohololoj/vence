#include "win_prelude.h"
#include "ferret.hpp"
#include "httplib.h"
#include "api.hpp"
#include "server.hpp"
#include "db.hpp"
#include "loader.hpp"
#include "settings.hpp"

#define WINDOW_WIDTH 1920
#define WINDOW_HEIGHT 1080
#define TOTAL_SETTINGS 2
#define BASE_FILE_STORAGE 

extern VenceAPI* Gapi;

struct Settings{ //Длина названия параметра 256 символов макс.
	WCHAR* serverWorkpath;
	DWORD bServerWorkpath;

	WCHAR* dbName;
	DWORD bDBName;
};
struct SettingsLinePtr{
	int keyStart;
	int keyEnd;
	int valStart;
	int valEnd;
};

WCHAR* cwd = NULL; //слэш на конце

void fall(const WCHAR* message){
	MessageBoxW(NULL, message, L"Ошибка", MB_OK | MB_ICONERROR);
	exit(1);
}

LRESULT CALLBACK ServeFunction(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam){
	switch(msg){
		case WM_APP_POST_JSON: {
            std::wstring* msgCopy = reinterpret_cast<std::wstring*>(lParam);
            if (msgCopy) {
                if (Gapi) {
                    Gapi->postMessageJSON(msgCopy->c_str());
                }
                delete msgCopy;
            }
            return 0;
        }
		case WM_DESTROY:{
			PostQuitMessage(0);
			break;
		}
		case WM_PAINT: {
		    PAINTSTRUCT ps;
		    HDC hdc = BeginPaint(hwnd, &ps);
		    FillRect(hdc, &ps.rcPaint, (HBRUSH)(COLOR_WINDOW + 1));
		    EndPaint(hwnd, &ps);
		    return 0;
		}
	}
	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void getCWD(){
	DWORD size = 32768;
	DWORD cWrote = 0;
	cwd = (WCHAR*)malloc(size*sizeof(WCHAR));
	if(cwd == NULL){
		fall(L"Не достаточно памяти под CWD строку");
	}

	cWrote = GetModuleFileNameW(NULL, cwd, size);
	if(cWrote == size || cWrote == 0){
		fall(L"Получен невалидный cwd");
	}

	WCHAR *slash = wcsrchr(cwd, L'\\');
	if(slash){
		*(slash+1) = L'\0';
	}
	else{
		fall(L"Получен невалидный cwd");
	}
}

int WINAPI wWinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPWSTR lpCmdLine,
	int nShowCmd
){

	RECT rect;
	bool status;
	SystemParametersInfoW(SPI_GETWORKAREA, 0, &rect, 0);
	
	WVWindowParams wvWindowParams = {
		L"Vence",                                                                                           // wchar_t title[127];
		(int)(rect.right - WINDOW_WIDTH), (int)(rect.bottom - WINDOW_HEIGHT), WINDOW_WIDTH, WINDOW_HEIGHT,  // unsigned int x, y, width, height;
		L"VenceApp",                                                                                        // const wchar_t* className;
		ServeFunction,                                                                                      // LRESULT (CALLBACK* ServeFunction)(HWND, UINT, WPARAM, LPARAM);
		hInstance                                                                                           // HINSTANCE hInstance;
	};

	getCWD();

	VenceAPI* api = new VenceAPI();
	
	status = api->init();
	if(!status){fall(L"Не удалось инициализировать VenceAPI");}

	Ferret ferret;
	ferret.CreateWVWindow(wvWindowParams, api);
	
	FerretHost* ferretHost = ferret.CreateFerretHost();

	DBSettings dbSettings;
	dbSettings.dbFileName = L"vence.db";
	
	VenceDB* db = new VenceDB();
	int dbStatus = db->init(&dbSettings);
	switch(dbStatus){
		case DB_FAILED_TO_OPEN: {
			fall(L"Не удалось создать/открыть файл базы данных");
		}
		case DB_FAILED_TO_MIGRATE: {
			fall(L"Миграция базы данных не удалась");
		}
	}

	api->setGdb(db);

	SettingsController* settingsController = new SettingsController(db);
	ReturnCodes venceStatus = settingsController->init();
	if(venceStatus != VENCE_OK){
		std::wstring message = L"Settings init failed, errCode: " + std::to_wstring(venceStatus);
		fall(message.c_str());
	}

	VenceLoader* loader = new VenceLoader(db, api);
	api->setLoaderPtr(loader);
	api->setMainHWND(ferret.GetHWND());

	ServerSettings serverSettings;
	std::wstring serverWorkpath = cwd;
	serverWorkpath += L"/";
	serverSettings.workpath = serverWorkpath.data();
	VenceServer* server = new VenceServer(&serverSettings, db, api, settingsController);
	int port = server->startServer();
	if(port == SRV_NO_PORT){
		fall(L"Не удалось получить свободный порт");
	}

	if(!api->bind(ferretHost, &ferret)){
		fall(L"Не удалось прокинуть методы в JS");
	}
	// ferret.OpenHTMLFile(L"index.html");
	// std::wstring url = L"http://127.0.0.1:" + std::to_wstring(port);
	ferret.CreateOverlay(api);
	// ferret.OpenURL(url);
	ferret.OpenURL(L"http://127.0.0.1:5443");

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0)) {
	    TranslateMessage(&msg);
	    DispatchMessageW(&msg);
	}
	
	return (int)msg.wParam;
}