#pragma once
#include "win_prelude.h"
#include <string>
#include "returnCodes.hpp"
#include <atomic>

class VenceAPI;
class VenceDB;
struct LoadVideo;

#define MAX_NT_PATH 32768
#define LOADER_MAX_RETRIES 5

struct ParseResult{
    INT64 bDownloaded;
    INT64 bTotal;
    INT64 bsSpeed;
};
struct UpdateVideoState{
	INT64 id;
	int state;
	int error;
	int error_type;
};
#define UPDATE_UPLOAD_VIDEO_EMPTY_VALUE -1
struct UpdateUploadVideo{
	INT64 id;
	WCHAR* name = NULL;
	int origin_type = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	WCHAR* absolute_path = NULL;
	WCHAR* url = NULL;
	WCHAR* file_extension = NULL;
	INT64 file_size_bytes = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	INT64 duration_ms = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int has_preview = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int has_meta = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int state = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int error = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int error_type = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int codec = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int recode_recommended = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	int is_encrypted = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
	INT64 updated_at = UPDATE_UPLOAD_VIDEO_EMPTY_VALUE;
};

class VenceLoader{
	private:
		VenceDB* db = NULL;
		VenceAPI* api = NULL;
		std::atomic<bool> busy = false;
		bool track_upload = true;

		void updateVideoOperationProgress(INT64 id, int percents);
		void orderPushNewUploadTask(TaskData* td, INT64 updatedAt);
		void orderUpdateVideoState(UpdateVideoState* uvs);
		void orderUpdateUploadVideoData(UpdateUploadVideo* uuv);
		void orderUpdateUploadVideoFileInfo(SetVideoFileInfo* svfi);

		ReturnCodes updateVideoFileInfo(LoadVideo* lv, SetVideoFileInfo* svfi);

		void downloadVideo(DownloadVideo* dv, LoaderSettings* ls);
		void loadVideo(LoadVideo* lv, LoaderSettings* ls);

		void workerProc();
		void startWorker();

		void parseYtDlpLine(char outBuf[], DWORD* offset, std::string& line, std::string& error, std::string& fileName, bool* parsed, ParseResult* pr);
		void onVideoDownloadProgress(ParseResult* pr, INT64 videoId);

		bool getSaveHandle(HANDLE *saveHFile, std::wstring path);
		int getPercents(INT64 bFileSize, INT64 bProcessed);
		ReturnCodes updateVideoState(UpdateVideoState* uvs);
		ReturnCodes deleteVideoUpload(INT64 videoId);

	public:

		ReturnCodes handleInputURLs(BSTR urls, UINT urlsLen);
		ReturnCodes handleInputPaths(BSTR paths, UINT pathsLen);
		void handleFilesDropW(const WCHAR* paths);
		void handleFilesDropA(const char* paths);

		ReturnCodes saveTask(TaskData* td);
		
		void setTrackUpload(bool track);

		VenceLoader(VenceDB* db, VenceAPI* api);
		~VenceLoader();
};