#include "win_prelude.h"
#include "ferret.hpp"
#include "HTTPLoader.hpp"

#define INTEGRATION_FFMPEG 1
#define INTEGRATION_YTDLP 2
#define INTEGRATION_WHISPER 3

extern WCHAR* cwd;

class VenceLoader;

HRESULT handleDrag(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT handleOpenFileDialog(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT setTrackUpload(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT downloadFfmpeg(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT deleteFfmpeg(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT cancelFfmpeg(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT downloadYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT deleteYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT cancelYtdlp(WORD flags, DISPPARAMS* params, VARIANT* result);
HRESULT downloadWhisper(WORD flags, DISPPARAMS* params, VARIANT* result);

int preloadLocalVideoW(WCHAR* path);
int preloadLocalVideoA(char* path);

void downloadFfmpegWorker();
void downloadYtdlpWorker();

class VenceAPI{

	private:
	FerretHost* ferretHost;
	VenceLoader* loader;

	public:

		VenceAPI();
		~VenceAPI();

		bool init();

		void postMessageJSON(const WCHAR* message);
		void orderUpdateUploads();
		void sendVenceCode(int code);

		void onDragEnter();
		void onDragLeave();
		void onFileDropW(const WCHAR* paths);
		void onFileDropA(const char* paths);

		bool bind(FerretHost* ferretHost, Ferret* ferret);
		void setLoaderPtr(VenceLoader* loader);
		void setMainHWND(HWND hwnd);
};