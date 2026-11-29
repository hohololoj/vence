#pragma once
#include "win_prelude.h"
#include <string>
#include "returnCodes.hpp"

class VenceAPI;
class VenceDB;
struct LoadVideo;

extern bool track_upload;

#define MAX_NT_PATH 32768

class VenceLoader{
	private:
		VenceDB* db = NULL;
		VenceAPI* api = NULL;

		void updateVideoOperationProgress(INT64 id, int percents);
		void updateVideoState(INT64 id, int state, int error, int error_type);
		bool isFile(WCHAR* path);
		bool getSaveHandle(HANDLE *saveHFile, std::wstring path);
		int getPercents(INT64 bFileSize, INT64 bProcessed);

	public:
		VenceLoader(VenceDB* db, VenceAPI* api);
		~VenceLoader();

		void handleDropFilesW(const WCHAR* paths);
		void handleDropFilesA(const char* paths);

		void handleReadyPreload();
		
		ReturnCodes saveLocalVideoW(WCHAR* path);
		ReturnCodes saveLocalVideoA(char* path);
		
		ReturnCodes preloadSavedVideos();
		
		ReturnCodes preloadLocalVideo(LoadVideo* lv);
		ReturnCodes preloadURLVideo(LoadVideo* lv);
};