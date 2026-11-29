#include "win_prelude.h"
#include "loader.hpp"
#include "returnCodes.hpp"
#include "api.hpp"
#include "db.hpp"
#include <string>


VenceLoader::VenceLoader(VenceDB* db, VenceAPI* api){
	this->db = db;
	this->api = api;
};
VenceLoader::~VenceLoader(){};

void VenceLoader::updateVideoOperationProgress(INT64 id, int percents){
	std::wstring message = L"{\"event\": \"updateLoadingStatus\", \"status\": [";
	message += std::to_wstring(id);
	message += L",";
	message += std::to_wstring(percents);
	message += L"]}";
	this->api->postMessageJSON(message.c_str());
}
void VenceLoader::updateVideoState(INT64 id, int state, int error, int error_type){
	std::wstring message = L"{\"event\": \"updateVideoState\", \"id\": " +
	std::to_wstring(id) + 
	L", \"state\": " +
	std::to_wstring(state) +
	L", \"error\": " +
	(error ? L"true" : L"false") + 
	L", \"error_type\": " +
	std::to_wstring(error_type) +
	L"}";
	this->api->postMessageJSON(message.c_str());
}

void VenceLoader::handleDropFilesW(const WCHAR *paths) {
	WCHAR workBuf[MAX_NT_PATH];
	int workBufIdx = 0;

	int index = 0;
	while (index < MAX_NT_PATH && paths[index] != L'\0') {
		while (workBufIdx < MAX_NT_PATH && paths[index] != L'\0') {
			workBuf[workBufIdx] = paths[index];
			index++;
			workBufIdx++;
		}
		index++;
		workBuf[workBufIdx] = L'\0';

		int status = saveLocalVideoW(workBuf);
		if (status != VENCE_OK) {
			std::wstring message = L"{\"event\": \"error\", \"errCode\": " + std::to_wstring(status) + L"}";
			this->api->postMessageJSON(message.c_str());
		}

		workBufIdx = 0;
	}

	std::wstring message = L"{\"event\": \"preloadSteady\"}";
	this->api->postMessageJSON(message.c_str());
	this->handleReadyPreload();
}

void VenceLoader::handleDropFilesA(const char *paths) {
	char workBuf[MAX_NT_PATH];
	int workBufIdx = 0;

	int index = 0;
	while (index < MAX_NT_PATH && paths[index] != '\0') {
		while (workBufIdx < MAX_NT_PATH && paths[index] != '\0') {
			workBuf[workBufIdx] = paths[index];
			index++;
			workBufIdx++;
		}
		index++;
		workBuf[workBufIdx] = '\0';

		int status = saveLocalVideoA(workBuf);
		if (status != VENCE_OK) {
			std::wstring message = L"{\"event\": \"error\", \"errCode\": " + std::to_wstring(status) + L"}";
			this->api->postMessageJSON(message.c_str());
		}

		workBufIdx = 0;
	}
}

void VenceLoader::handleReadyPreload(){
	int status = this->preloadSavedVideos();
	if(status != VENCE_OK){
		std::wstring message = L"{\"event\": \"error\", \"errCode\": " + std::to_wstring(status) + L"}";
		this->api->postMessageJSON(message.c_str());
	}
}

bool VenceLoader::isFile(WCHAR* path){
	HANDLE hFile = CreateFileW(
		path,
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	
	DWORD attr = GetFileAttributesW(path);
	bool exists = (attr != INVALID_FILE_ATTRIBUTES);
	bool isDir  = exists && (attr & FILE_ATTRIBUTE_DIRECTORY);
	bool isFile = exists && !isDir;

	if(hFile != INVALID_HANDLE_VALUE){
		CloseHandle(hFile);
		return exists&&isFile;
	}
	return false;
}

bool VenceLoader::getSaveHandle(HANDLE *saveHFile, std::wstring path) {
	*saveHFile = CreateFileW(path.c_str(), GENERIC_WRITE | GENERIC_READ, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (*saveHFile == INVALID_HANDLE_VALUE) {
		return false;
	}
	return true;
}

int VenceLoader::getPercents(INT64 bFileSize, INT64 bProcessed) {
	if (bFileSize <= 0)
		return 100;
	if (bProcessed <= 0)
		return 0;
	if (bProcessed >= bFileSize)
		return 100;
	return (int)(bProcessed * 100 / bFileSize);
}

ReturnCodes VenceLoader::saveLocalVideoW(WCHAR* path){
	PreloadVideo* pv = (PreloadVideo*)malloc(sizeof(PreloadVideo));
	if(pv == NULL){
		return VENCE_NO_MEMORY;
	}

	int lastDotIndex = -1;
	int lastSlashIndex = -1;
	int index = 0;
	while(path[index] != L'\0'){
		if(path[index] == L'.'){
			lastDotIndex = index;
		}
		if(path[index] == '/' || path[index] == '\\'){
			lastSlashIndex = index;
		}
		index++;
	}
	if(lastDotIndex == -1 || (index-lastDotIndex == 1)){
		free(pv);
		return VENCE_FILE_EXTENSION_NOT_FOUND;
	}
	if(lastSlashIndex == -1 || index - lastSlashIndex < 3){
		free(pv);
		return VENCE_FILE_NAME_NOT_VALID;
	}
	if(lastSlashIndex > lastDotIndex){
		free(pv);
		return VENCE_FILE_NOT_VALID;
	}
	
	int extLen = index-lastDotIndex-1;

	memcpy(pv->fileExtension, path+lastDotIndex+1, (min(extLen, MAX_FILE_EXTENSION_CHARS))*sizeof(WCHAR));
	pv->fileExtension[min(extLen, MAX_FILE_EXTENSION_CHARS)] = '\0';

	int fileNameLen = index-lastSlashIndex-1;

	memcpy(pv->name, path+lastSlashIndex+1, (min(fileNameLen, MAX_FILE_NAME_CHARS))*sizeof(WCHAR));
	pv->name[min(fileNameLen, MAX_FILE_NAME_CHARS)] = '\0';

	pv->origin_type = ORIGIN_FILE;
	pv->origin = path;
	pv->state = VIDEO_PRELOADING_STATE;

	int status = this->db->preloadVideo(pv);
	
	if(pv){free(pv);}
	return mapDBCodes(status);
}
ReturnCodes VenceLoader::saveLocalVideoA(char* path){
	WCHAR* wPath = (WCHAR*)malloc(MAX_NT_PATH*sizeof(WCHAR));
	if(wPath == NULL){return VENCE_NO_MEMORY;}

	if(MultiByteToWideChar(CP_ACP, 0, path, -1, wPath, MAX_NT_PATH) == 0){
		goto exit_fail;
	}
	if(this->isFile(wPath)){
		goto exit_success;
	}
	if(MultiByteToWideChar(CP_UTF8, 0, path, -1, wPath, MAX_NT_PATH) == 0){
		goto exit_fail;
	}
	if(this->isFile(wPath)){
		goto exit_success;
	}
	
	exit_fail: {
		free(wPath);
		return VENCE_BAD_INPUT;
	}
	exit_success: {
		ReturnCodes status = saveLocalVideoW(wPath);
		free(wPath);
		return status;
	}
}

ReturnCodes VenceLoader::preloadSavedVideos(){
	INT64 cVideos = 0;
	LoadVideo* lvb = NULL;
	
	int status = this->db->getVideosToPreload(&cVideos, &lvb);
	if(status != DB_OK){
		if(cVideos != 0){
			for(INT64 i = 0; i < cVideos; i++){
				if(lvb[i].origin){free(lvb[i].origin);}
			}
			if(lvb){free(lvb);}
		}
		return mapDBCodes(status);
	}

	for(INT64 i = 0; i < cVideos; i++){
		if(lvb[i].origin_type == ORIGIN_FILE){
			status = this->preloadLocalVideo(&(lvb[i]));
			if (status != VENCE_OK) {
				int dbstatus = this->db->updateVideoState(lvb[i].id, VIDEO_PRELOAD_STATE_FAIL, 1, VENCE_UNKNOWN_ORIGIN);
				if (dbstatus != DB_OK) {
					this->api->sendVenceCode(mapDBCodes(dbstatus));
				}
				this->api->sendVenceCode(status);
				this->updateVideoState(lvb[i].id, VIDEO_PRELOAD_STATE_FAIL, 1, mapDBCodes(status));
				continue;
			}
		}
		else if(lvb[i].origin_type == ORIGIN_URL){
			status = this->preloadURLVideo(&(lvb[i]));
		}
		else{
			int dbstatus = this->db->updateVideoState(lvb[i].id, VIDEO_PRELOAD_STATE_FAIL, 1, VENCE_UNKNOWN_ORIGIN);
			if(dbstatus != DB_OK){
				this->api->sendVenceCode(mapDBCodes(dbstatus));
			}
			this->api->sendVenceCode(VENCE_UNKNOWN_ORIGIN);
			this->updateVideoState(lvb[i].id, VIDEO_PRELOAD_STATE_FAIL, 1, VENCE_UNKNOWN_ORIGIN);
		}
		if(lvb[i].origin){free(lvb[i].origin);}
		this->updateVideoState(lvb[i].id, VIDEO_PREVIEW_LOAD_PENDING, 0, VENCE_OK);
	}

	free(lvb);
	return VENCE_OK;
}
		
ReturnCodes VenceLoader::preloadLocalVideo(LoadVideo* lv){
	HANDLE hFile = CreateFileW(
		lv->origin,
		GENERIC_READ,
		FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	if(hFile == INVALID_HANDLE_VALUE){
		return VENCE_FILE_NOT_ACCESSIBLE;
	}

	LARGE_INTEGER size;
	if(!GetFileSizeEx(hFile, &size)){
		ReturnCodes returnCode = mapGetLastError();
		CloseHandle(hFile);
		return returnCode;
	}
	INT64 bFileSize = size.QuadPart;

	int status = this->db->updateVideoSize(lv->id, bFileSize);
	if(status != DB_OK){
		CloseHandle(hFile);
		return mapDBCodes(status);
	}

	std::wstring absoluteSaveDir = cwd;
	absoluteSaveDir += L"/videos/";
	std::wstring absoluteSavePath = absoluteSaveDir + std::to_wstring(lv->id);
	absoluteSavePath += L".vence";

	HANDLE hSaveFile = INVALID_HANDLE_VALUE;
	DWORD err = ERROR_SUCCESS;
	bool tried = false;

	retry:{
		if(!getSaveHandle(&hSaveFile, absoluteSavePath)){
			err = GetLastError();
			if(err == ERROR_PATH_NOT_FOUND ){
				if(!CreateDirectoryW(absoluteSaveDir.c_str(), NULL)){
					err = GetLastError();
					if(err == ERROR_ALREADY_EXISTS){
						if(tried){goto done;}
						tried = true;
						goto retry;
					}
					goto done;
				}
				if(tried){goto done;}
				else{
					tried = true;
					goto retry;
				}
			}
		}
	}
	done:{
		if(hSaveFile == INVALID_HANDLE_VALUE){
			CloseHandle(hFile);
			return mapGetLastError();
		}
	}

	int bufSize = 1<<22;
	BYTE* buf = (BYTE*)malloc(bufSize);
	if(buf == NULL){
		bufSize = 1<<15;
		buf = (BYTE*)malloc(bufSize);
		if(buf == NULL){
			CloseHandle(hFile);
			CloseHandle(hSaveFile);
			return VENCE_NO_MEMORY;
		}
	}

	DWORD read = 0;
	INT64 totalWritten = 0;
	BOOL readOK = TRUE;
	BOOL writeOK = TRUE;

	int lastpercents = -1;
	while (true) {
		readOK = ReadFile(hFile, buf, bufSize, &read, NULL);
		if (!readOK) {
			break;
		}
		if (read == 0) {
			break;
		}

		DWORD offset = 0;
		while (offset < read) {
			DWORD writtenNow = 0;
			if (!WriteFile(hSaveFile, buf + offset, read - offset, &writtenNow, NULL)) {
				writeOK = FALSE;
				break;
			}
			if (writtenNow == 0) {
				writeOK = FALSE;
				break;
			}
			offset += writtenNow;
		}
		if (!writeOK) {
			break;
		}

		totalWritten += read;

		if (track_upload) {
			int percents = this->getPercents(bFileSize, totalWritten);
			if (percents != lastpercents) {
				lastpercents = percents;
				updateVideoOperationProgress(lv->id, percents);
			}
		}
	}

	if(totalWritten == 0){
		CloseHandle(hFile);
		CloseHandle(hSaveFile);
		free(buf);
		int dbstatus = this->db->updateVideoState(lv->id, VIDEO_PRELOAD_STATE_FAIL, 1, VENCE_FILE_EMPTY);
		if(dbstatus != DB_OK){
			CloseHandle(hFile);
			CloseHandle(hSaveFile);
			return mapDBCodes(dbstatus);
		}
		return VENCE_FILE_EMPTY;
	}

	if(!writeOK || !readOK){
		CloseHandle(hFile);
		CloseHandle(hSaveFile);
		free(buf);
		int dbstatus = this->db->updateVideoState(lv->id, VIDEO_PRELOAD_STATE_FAIL, 1, VENCE_COULDNT_COPY_FILE);
		if(dbstatus != DB_OK){
			CloseHandle(hFile);
			CloseHandle(hSaveFile);
			return mapDBCodes(dbstatus);
		}
		return VENCE_COULDNT_COPY_FILE;
	}

	int dbstatus = this->db->updateVideoState(lv->id, VIDEO_PREVIEW_LOAD_PENDING, NULL, NULL);
	if (dbstatus != DB_OK) {
		CloseHandle(hFile);
		CloseHandle(hSaveFile);
		return mapDBCodes(dbstatus);
	}
	CloseHandle(hFile);
	CloseHandle(hSaveFile);
	free(buf);
	return VENCE_OK;
}
ReturnCodes VenceLoader::preloadURLVideo(LoadVideo* lv){
	return VENCE_OK;
}