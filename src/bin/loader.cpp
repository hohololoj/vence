#include "win_prelude.h"
#include "loader.hpp"
#include "returnCodes.hpp"
#include "api.hpp"
#include "db.hpp"
#include <string>
#include <thread>
#include <atomic>
#pragma warning(push)
#pragma warning(disable: 4996)
#pragma warning(disable: 5054)
#include "rapidjson/document.h"
#include "rapidjson/error/en.h"
#include "rapidjson/writer.h"
#include "rapidjson/stringbuffer.h"
#pragma warning(pop)
#include <malloc.h>

static INT64 lastPercents = -1;

//private

//Общие
//отправляет ивент в js, обновляет прогресс бар по айди
void VenceLoader::updateVideoOperationProgress(INT64 id, int percents){
	std::wstring message = L"{\"event\": \"updateLoadingStatus\", \"status\": [";
	message += std::to_wstring(id);
	message += L",";
	message += std::to_wstring(percents);
	message += L"]}";
	this->api->postMessageJSON(message.c_str());
}
//отправляет ивент в js, пушит новое видео в uploads state (loaderController)
void VenceLoader::orderPushNewUploadTask(TaskData* td, INT64 updatedAt){
	if(td->videoId == -1){
		std::wstring out = L"received not filled id, absolutePath: ";
		out += td->absolutePath != NULL ? td->absolutePath : L"NULL";
		out += L" url: ";
		out += td->url != NULL ? td->url : L"NULL";
		OutputDebugStringW(out.c_str());
		return;
	}
	std::wstring message = L"{\"event\": \"orderPushNewUploadTask\", \"task\": { \"id\": ";
	message += std::to_wstring(td->videoId);
	message += L", \"name\": \"Untitled\", \"state\": ";
	message += std::to_wstring(td->state);
	message += L", \"origin_type\": ";
	message += std::to_wstring(td->originType);
	message += L", \"updatedAt\": ";
	message += std::to_wstring(updatedAt);
	message += L"}}";
	this->api->postMessageJSON(message.c_str());

	std::wstring out = L"orderToPush data: " + message;
	OutputDebugStringW(out.c_str());
	return;
}
//отправляет ивент в js, обновляет точечно стейт видео
void VenceLoader::orderUpdateVideoState(UpdateVideoState* uvs){
	std::wstring json = L"{\"event\": \"updateVideoState\", \"id\": ";
	json += std::to_wstring(uvs->id);
	json += L", \"state\": ";
	json += std::to_wstring(uvs->state);
	json += L", \"error\": ";
	json += uvs->error ? L"true" : L"false";
	json += L", \"error_type\": ";
	json += std::to_wstring(uvs->error_type);
	json += L"}";
	this->api->postMessageJSON(json.c_str());
}
void VenceLoader::orderUpdateUploadVideoData(UpdateUploadVideo* uuv){
	std::wstring jsonStr = L"{\"event\": \"orderUpdateUploadVideoData\", \"data\": {";

	jsonStr += L"\"id\": ";
	jsonStr += std::to_wstring(uuv->id);

	// name: string;
	if(uuv->name != NULL){
		jsonStr += L", \"name\": \"";
		jsonStr += uuv->name;
		jsonStr += L"\"";
	}

	// file_extension: string;
	if(uuv->file_extension != NULL){
		jsonStr += L", \"file_extension\": \"";
		jsonStr += uuv->file_extension;
		jsonStr += L"\"";
	}

	// file_size_bytes: number;
	if(uuv->file_size_bytes != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"file_size_bytes\": ";
		jsonStr += std::to_wstring(uuv->file_size_bytes);
	}

	// has_preview: boolean;
	if(uuv->has_preview != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"has_preview\": ";
		jsonStr += uuv->has_preview == TRUE ? L"true" : L"false";
	}

	// has_meta: boolean;
	if(uuv->has_meta != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"has_meta\": ";
		jsonStr += uuv->has_meta == TRUE ? L"true" : L"false";
	}

	// duration_ms: number;
	if(uuv->duration_ms != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"duration_ms\": ";
		jsonStr += std::to_wstring(uuv->duration_ms);
	}

	// state: VideoStates;
	if(uuv->state != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"state\": ";
		jsonStr += std::to_wstring(uuv->state);
	}

	// error: boolean;
	if(uuv->error != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"error\": ";
		jsonStr += uuv->error == TRUE ? L"true" : L"false";
	}

	// error_type: number;
	if(uuv->error_type != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"error_type\": ";
		jsonStr += std::to_wstring(uuv->error_type);
	}

	// codec: number;
	if(uuv->codec != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"codec\": ";
		jsonStr += std::to_wstring(uuv->codec);
	}

	// recode_recommended: boolean;
	if(uuv->recode_recommended != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"recode_recommended\": ";
		jsonStr += uuv->recode_recommended == TRUE ? L"true" : L"false";
	}

	// is_encrypted: boolean;
	if(uuv->is_encrypted != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"is_encrypted\": ";
		jsonStr += uuv->is_encrypted == TRUE ? L"true" : L"false";
	}

	// updated_at: number;
	if(uuv->updated_at != UPDATE_UPLOAD_VIDEO_EMPTY_VALUE){
		jsonStr += L", \"updated_at\": ";
		jsonStr += std::to_wstring(uuv->updated_at);
	}

	jsonStr += L"}}";

	this->api->postMessageJSON(jsonStr.c_str());
}
void VenceLoader::orderUpdateUploadVideoFileInfo(SetVideoFileInfo* svfi){
	UpdateUploadVideo uuv{};
	uuv.id = svfi->id;
	uuv.name = svfi->name;
	uuv.file_extension = svfi->fileExtension;
	this->orderUpdateUploadVideoData(&uuv);
}

void VenceLoader::parseYtDlpLine(char outBuf[], DWORD* offset, std::string& line, std::string& error, std::string& fileName, bool* parsed, ParseResult* pr) {
    *parsed = false;
    DWORD limit = *offset;

    DWORD nlIdx = limit;
    for (DWORD i = 0; i < limit; i++) {
        if (outBuf[i] == '\n') {
            nlIdx = i;
            break;
        }
    }

    if (nlIdx == limit) {
        return;
    }

    DWORD lineLen = nlIdx;
    if (lineLen > 0 && outBuf[lineLen - 1] == '\r') {
        lineLen--;
    }

    if (lineLen > 0) {
        rapidjson::Document d;
        d.Parse(outBuf, lineLen);

        if (d.HasParseError() || !d.IsObject()) {
            error.assign(outBuf, lineLen);
            *parsed = false;
        }
        else {
            *parsed = true;

            if (d.HasMember("status") && d["status"].IsString()) {
			    const char* st = d["status"].GetString();
			    if (strcmp(st, "finished") == 0) {
			        if (d.HasMember("filename") && d["filename"].IsString()) {
			            fileName.assign(d["filename"].GetString(), d["filename"].GetStringLength());
			        }
			        lastPercents = -1;
			    }
			    else if (strcmp(st, "done") == 0) {
			        if (d.HasMember("filepath") && d["filepath"].IsString()) {
			            fileName.assign(d["filepath"].GetString(), d["filepath"].GetStringLength());
			        }
			    }
			}

            if (d.HasMember("total_bytes") && d["total_bytes"].IsNumber()) {
                pr->bTotal = (INT64)(d["total_bytes"].GetDouble());
            }
            else if (d.HasMember("total_bytes_estimate") && d["total_bytes_estimate"].IsNumber()) {
                pr->bTotal = (INT64)(d["total_bytes_estimate"].GetDouble());
            }

            if (d.HasMember("downloaded_bytes") && d["downloaded_bytes"].IsNumber()) {
                pr->bDownloaded = (INT64)(d["downloaded_bytes"].GetDouble());
            }

            if (d.HasMember("speed") && d["speed"].IsNumber()) {
                pr->bsSpeed = (INT64)(d["speed"].GetDouble());
            }
        }
    }

    DWORD nextStart = nlIdx + 1;
    DWORD remaining = limit - nextStart;

    if (remaining > 0) {
        memmove(outBuf, outBuf + nextStart, remaining);
    }
    outBuf[remaining] = '\0';
    *offset = remaining;
}
void VenceLoader::onVideoDownloadProgress(ParseResult* pr, INT64 videoId){
	INT64 percents;
	if(pr->bTotal != 0){
		percents = (INT64)pr->bDownloaded*100/pr->bTotal;
	}
	else{
		percents = 0;
	}
	if(percents == lastPercents){return;}

	lastPercents = percents;
	std::wstring out;
	out.reserve(256);

	out += L"{\"event\": \"updateLoadingStatus\", \"status\": [";
	out += std::to_wstring(videoId);
	out += L",";
	out += std::to_wstring(percents);
	out += L"]}";

	this->api->postMessageJSON(out.c_str());
	return;
}
ReturnCodes VenceLoader::updateVideoFileInfo(LoadVideo* lv, SetVideoFileInfo* svfi){
	int lastSlashIndex = -1;
	int lastDotIndex = -1;

	int pathLen = (int)wcslen(lv->absolutePath);

	const WCHAR* path = lv->absolutePath;
	
	for(int i = pathLen-1; i >= 0; i--){
		if((path[i] == L'\\' || path[i] == L'/')){
			lastSlashIndex = i;
			break;
		}
		if(path[i] == L'.' && lastDotIndex == -1){
			lastDotIndex = i;
			continue;
		}
	}

	if(
		lastSlashIndex > lastDotIndex ||
		lastSlashIndex == -1 || lastDotIndex == -1
	){
		return VENCE_FILE_NAME_NOT_VALID;
	}
	
	
	int fileNameLen = pathLen - lastSlashIndex - 1;
	int extLen = pathLen - lastDotIndex - 1;
	
	if(
		fileNameLen == 0 || fileNameLen > MAX_FILE_NAME_CHARS ||
		extLen == 0 || extLen > MAX_FILE_EXTENSION_CHARS
	){
		return VENCE_FILE_NAME_NOT_VALID;
	}
	
	svfi->id = lv->id;

	memcpy(svfi->name, path+lastSlashIndex+1, fileNameLen*sizeof(WCHAR));
	svfi->name[fileNameLen] = L'\0';

	memcpy(svfi->fileExtension, path+lastDotIndex+1, extLen*sizeof(WCHAR));
	svfi->fileExtension[extLen] = L'\0';

	int dbStatus = this->db->setVideoFileInfo(svfi);
	if(dbStatus != DB_OK){
		return mapDBCodes(dbStatus);
	}

	return VENCE_OK;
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
ReturnCodes VenceLoader::updateVideoState(UpdateVideoState* uvs){
	int dbStatus = this->db->updateVideoState(uvs->id, uvs->state, uvs->error, uvs->error_type);
	if(dbStatus != DB_OK){
		return mapDBCodes(dbStatus);
	}
	this->orderUpdateVideoState(uvs);
	return VENCE_OK;
}
ReturnCodes VenceLoader::deleteVideoUpload(INT64 videoId){
	int dbStatus = this->db->deleteVideoById(videoId);
	std::wstring message = L"{ \"event\": \"orderDeleteUploadTask\", \"videoId\": ";
	message += std::to_wstring(videoId);
	message += L"}";
	this->api->postMessageJSON(message.c_str());
	return mapDBCodes(dbStatus);
}

//Задачи
void VenceLoader::downloadVideo(DownloadVideo* dv, LoaderSettings* ls){
	int maxVideoResolution = ls->maxVideoHeight;

	UpdateVideoState uvs;
	uvs.id = dv->id;
	uvs.error = 0;
	uvs.error_type = VIDEO_EMPTY_ERROR;
	uvs.state = VIDEO_DOWNLOADING;

	ReturnCodes rc = this->updateVideoState(&uvs);
	if(rc != VENCE_OK){
		this->api->sendVenceCode(rc);
		free(dv->url);
		return;
	}

	Integrations integrations;
	this->api->fillIntegrations(&integrations);

	bool ffmpegInstalled = integrations.ffmpeg_state == INTEGRATION_INSTALLED;

	std::wstring resFilter = (maxVideoResolution > 0) ? L"[min_side<=" + std::to_wstring(maxVideoResolution) + L"]" : L"";

	std::wstring args = L"--quiet --progress --no-warnings --no-colors --newline --force-overwrites "
						L"--no-simulate "
						L"--print after_move:{\\\"status\\\":\\\"done\\\",\\\"filepath\\\":%(filepath)j} "
						L"--progress-template %(progress.{status,downloaded_bytes,total_bytes,total_bytes_estimate,speed,eta,filename})j ";

	if (ffmpegInstalled) {
		args += L"-f bv*" + resFilter + L"+ba/b" + resFilter +
				L"/bv*+ba/b "
				L"-S res,vcodec:h264:vp9,acodec:aac "
				L"--merge-output-format mp4 "
				L"--ffmpeg-location \"" +
				cwd + L"integrations\\ffmpeg\"";
	} else {
		args += L"-f b" + resFilter +
				L"/b "
				L"-S res,ext:mp4:webm,vcodec:h264:vp9";
	}
	char outBuf[4096];
	// создать трубы
	SECURITY_ATTRIBUTES sa{};
	sa.nLength = sizeof(SECURITY_ATTRIBUTES);
	sa.bInheritHandle = TRUE;
	sa.lpSecurityDescriptor = NULL;
	HANDLE hStdOutRead = INVALID_HANDLE_VALUE;
	HANDLE hStdOutWrite = INVALID_HANDLE_VALUE;
	if (!CreatePipe(&hStdOutRead, &hStdOutWrite, &sa, 0)) {
		DWORD errCode = GetLastError();
		ReturnCodes rc = mapGetLastError();
		std::wstring out = L"create pipe error, errCode: ";
		out += std::to_wstring(errCode);
		OutputDebugStringW(out.c_str());
		this->api->sendVenceCode(rc);
		free(dv->url);
		return;
	}
	// создать процесс
	STARTUPINFOW si{};
	si.cb = sizeof(si);
	si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
	si.wShowWindow = SW_HIDE;
	si.hStdOutput = hStdOutWrite;
	si.hStdError = hStdOutWrite;
	si.hStdInput = NULL;
	PROCESS_INFORMATION pi{};

	std::wstring o = cwd;
	o += L"tmp";

	std::wstring commandLine = L"\"";
	commandLine += cwd;
	commandLine += L"integrations\\ytdlp\\ytdlp.exe\" ";
	commandLine += args;
	commandLine += L" -P \"";
	commandLine += o;
	commandLine += L"\" \"";
	commandLine += dv->url;
	commandLine += L"\"";
	SetHandleInformation(hStdOutRead, HANDLE_FLAG_INHERIT, 0);
	BOOL ok = CreateProcessW(
		NULL,
		commandLine.data(),
		NULL,
		NULL,
		TRUE,
		CREATE_NO_WINDOW,
		NULL,
		NULL,
		&si,
		&pi
	);
	CloseHandle(hStdOutWrite);
	if(!ok){
		ReturnCodes rc = mapGetLastError();
		CloseHandle(hStdOutRead);
		free(dv->url);
		this->api->sendVenceCode(rc);
		return;
	}
	DWORD bRead = 0;
	DWORD offset = 0;
	DWORD newOffset = 0;
	std::string line;
	line.reserve(1024);
	std::string error;
	error.reserve(1024);
	std::string fileName;
	fileName.reserve(512);
	
	ParseResult pr;
	while(ReadFile(hStdOutRead, outBuf + offset, sizeof(outBuf) - offset, &bRead, NULL) && bRead > 0){
		offset += bRead;
		newOffset = offset;
		do{
			bool parsed = false;
			parseYtDlpLine(outBuf, &newOffset, line, error, fileName, &parsed, &pr);
			if(offset == newOffset){break;}
			offset = newOffset;
			
			if(parsed){
				onVideoDownloadProgress(&pr, dv->id);
			}
		}while(true);
	}
	WaitForSingleObject(pi.hProcess, INFINITE);
	DWORD exitCode = 0;
	GetExitCodeProcess(pi.hProcess, &exitCode);
	if(exitCode != 0){
		uvs.error = 1;
		uvs.error_type = VENCE_UNKNOWN;
		uvs.state = VIDEO_DOWNLOAD_ERROR;
		MessageBoxA(NULL, error.c_str(), "ytdlp error", MB_OK | MB_ICONERROR);
	}
	else{
		uvs.error = 0;
		uvs.error_type = VIDEO_EMPTY_ERROR;
		uvs.state = VIDEO_PRELOAD_PENDING;
	}
	rc = this->updateVideoState(&uvs);
	
	if(rc != VENCE_OK){
		this->api->sendVenceCode(rc);
	}

	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
	CloseHandle(hStdOutRead);
	free(dv->url);

	//Пока файлы при ошибке остаются висеть

	if(!fileName.empty()){
		WCHAR* wFileName;
		std::wstring b;
		if(fileName.length() < 4096){
			wFileName = (WCHAR*)_alloca((fileName.length()+1)*sizeof(WCHAR));
		}
		else{
			b.resize(fileName.length()+1);
			wFileName = b.data();
		}

		MultiByteToWideChar(CP_UTF8, 0, fileName.c_str(), (fileName.length()+1), wFileName, (fileName.length()+1));

		int dbStatus = this->db->setVideoPath(dv->id, wFileName);
		if(dbStatus != DB_OK){
			rc = mapDBCodes(dbStatus);
			DeleteFileW(wFileName);
			this->api->sendVenceCode(rc);
			this->deleteVideoUpload(dv->id);
		}
	}
}
void VenceLoader::loadVideo(LoadVideo* lv, LoaderSettings* ls){
	UpdateVideoState uvs;

	uvs.id = lv->id;
	uvs.error = 0;
	uvs.error_type = VIDEO_EMPTY_ERROR;
	uvs.state = VIDEO_PRELOADING_STATE;

	ReturnCodes rc = this->updateVideoState(&uvs);
	if(rc != VENCE_OK){
		this->api->sendVenceCode(rc);
		return;
	}

	SetVideoFileInfo svfi;

	rc = this->updateVideoFileInfo(lv, &svfi);
	if(rc != VENCE_OK){
		this->api->sendVenceCode(rc);
		uvs.error = 1;
		uvs.error_type = rc;
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;
		this->updateVideoState(&uvs);
		return;
	}

	this->orderUpdateUploadVideoFileInfo(&svfi);

	HANDLE hFile = CreateFileW(
		lv->absolutePath,
		GENERIC_READ,
		FILE_SHARE_READ | FILE_SHARE_DELETE,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	if(hFile == INVALID_HANDLE_VALUE){
		this->api->sendVenceCode(VENCE_FILE_NOT_ACCESSIBLE);
		uvs.error = 1;
		uvs.error_type = VENCE_FILE_NOT_ACCESSIBLE;
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;
		this->updateVideoState(&uvs);
		return;
	}

	LARGE_INTEGER size;
	if(!GetFileSizeEx(hFile, &size)){
		ReturnCodes returnCode = mapGetLastError();
		CloseHandle(hFile);
		this->api->sendVenceCode(returnCode);
		uvs.error = 1;
		uvs.error_type = returnCode;
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;
		this->updateVideoState(&uvs);
		return;
	}
	INT64 bFileSize = size.QuadPart;

	int status = this->db->updateVideoSize(lv->id, bFileSize);
	if(status != DB_OK){
		CloseHandle(hFile);
		this->api->sendVenceCode(mapDBCodes(status));
		uvs.error = 1;
		uvs.error_type = mapDBCodes(status);
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;
		this->updateVideoState(&uvs);
		return;
	}

	std::wstring absoluteSaveDir = cwd;
	absoluteSaveDir += L"videos\\";
	std::wstring absoluteSavePath = absoluteSaveDir + std::to_wstring(lv->id);
	absoluteSavePath += L".vence";

	HANDLE hSaveFile = INVALID_HANDLE_VALUE;
	DWORD err = ERROR_SUCCESS;
	bool tried = false;

	retry:{
		if(!this->getSaveHandle(&hSaveFile, absoluteSavePath)){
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
			ReturnCodes rc = mapGetLastError();
			this->api->sendVenceCode(rc);
			uvs.error = 1;
			uvs.error_type = rc;
			uvs.state = VIDEO_PRELOAD_STATE_FAIL;
			this->updateVideoState(&uvs);
			return;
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
			this->api->sendVenceCode(VENCE_NO_MEMORY);
			uvs.error = 1;
			uvs.error_type = VENCE_NO_MEMORY;
			uvs.state = VIDEO_PRELOAD_STATE_FAIL;
			this->updateVideoState(&uvs);
			return;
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

		if (this->track_upload) {
			int percents = this->getPercents(bFileSize, totalWritten);
			if (percents != lastpercents) {
				lastpercents = percents;
				updateVideoOperationProgress(lv->id, percents);
			}
		}
	}

	free(buf);

	if(totalWritten == 0){
		CloseHandle(hFile);
		CloseHandle(hSaveFile);

		uvs.error = 1;
		uvs.error_type = VENCE_FILE_EMPTY;
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;

		rc = this->updateVideoState(&uvs);
		if(rc != VENCE_OK){
			this->api->sendVenceCode(rc);
			return;
		}
		this->api->sendVenceCode(VENCE_FILE_EMPTY);
		return;
	}

	if(!writeOK || !readOK){
		CloseHandle(hFile);
		CloseHandle(hSaveFile);

		uvs.error = 1;
		uvs.error_type = VENCE_COULDNT_COPY_FILE;
		uvs.state = VIDEO_PRELOAD_STATE_FAIL;

		rc = this->updateVideoState(&uvs);
		if(rc != VENCE_OK){
			this->api->sendVenceCode(rc);
			return;
		}
		this->api->sendVenceCode(VENCE_COULDNT_COPY_FILE);
		return;
	}

	uvs.error = 0;
	uvs.error_type = VIDEO_EMPTY_ERROR;
	uvs.state = VIDEO_PREVIEW_LOAD_PENDING;

	rc = this->updateVideoState(&uvs);
	if (rc != VENCE_OK) {
		CloseHandle(hFile);
		CloseHandle(hSaveFile);
		this->api->sendVenceCode(rc);
		return;
	}

	CloseHandle(hFile);
	CloseHandle(hSaveFile);
	return;
}

void VenceLoader::workerProc(){
	std::wstring out;
	while(true){
		download: {
			OutputDebugStringW(L"enter download block");
			DownloadVideo dv;

			int dbStatus = this->db->getVideoToDownload(&dv);
			if(dbStatus != DB_OK){
				if(dbStatus == DB_NOT_FOUND){
					OutputDebugStringW(L"skipping download DB_NOT_FOUND");
					goto load;
				}
				else{
					out = L"error download block line: " + std::to_wstring(__LINE__);
					out += L", dbStatus: " + std::to_wstring(dbStatus);
					OutputDebugStringW(out.c_str());
					this->api->sendVenceCode(mapDBCodes(dbStatus));
					break;
				}
			}

			LoaderSettings ls;
			dbStatus = this->db->getLoaderSettings(&ls);
			if(dbStatus != DB_OK){
				out = L"error download block line: " + std::to_wstring(__LINE__);
				out += L", dbStatus: " + std::to_wstring(dbStatus);
				OutputDebugStringW(out.c_str());
				this->api->sendVenceCode(mapDBCodes(dbStatus));
				break;
			}
			this->downloadVideo(&dv, &ls);
			continue;
		}
		load: {
			LoadVideo lv;

			int dbStatus = this->db->getVideoToLoad(&lv);
			if(dbStatus != DB_OK){
				if(dbStatus == DB_NOT_FOUND){
					OutputDebugStringW(L"skipping load DB_NOT_FOUND");
					goto check;
				}
				else{
					out = L"error load block line: " + std::to_wstring(__LINE__);
					out += L", dbStatus: " + std::to_wstring(dbStatus);
					OutputDebugStringW(out.c_str());
					this->api->sendVenceCode(mapDBCodes(dbStatus));
					break;
				}
			}

			LoaderSettings ls;
			dbStatus = this->db->getLoaderSettings(&ls);
			if(dbStatus != DB_OK){
				out = L"error load block line: " + std::to_wstring(__LINE__);
				out += L", dbStatus: " + std::to_wstring(dbStatus);
				OutputDebugStringW(out.c_str());
				this->api->sendVenceCode(mapDBCodes(dbStatus));
				if(lv.absolutePath){free(lv.absolutePath);}
				break;
			}
			this->loadVideo(&lv, &ls);
			free(lv.absolutePath);
			continue;
		}
		check: {
			this->busy.store(false);

			bool hasPendingTask = false;
			int dbStatus = this->db->hasPendingTask(&hasPendingTask);

			if(dbStatus != DB_OK){
				out = L"error check block line: " + std::to_wstring(__LINE__);
				out += L", dbStatus: " + std::to_wstring(dbStatus);
				OutputDebugStringW(out.c_str());
				this->api->sendVenceCode(mapDBCodes(dbStatus));
				break;
			}

			if(hasPendingTask){
				if(this->busy.exchange(true) == false){
					continue;
				}
			}

			return;
		}
		exit: {
			break;
		}
	}
	this->busy.store(false);
}

void VenceLoader::startWorker(){
	if(this->busy.exchange(true) == false){
		std::thread(
			[this](){
				this->workerProc();
			}
		).detach();
	}
	return;
}

//public
void VenceLoader::handleFilesDropW(const WCHAR* paths){
	WCHAR workBuf[MAX_NT_PATH];
	int workBufIdx = 0;

	TaskData td;
	td.absolutePath;

	int index = 0;
	while (paths[index] != L'\0') {
		while (workBufIdx < MAX_NT_PATH - 1 && paths[index] != L'\0') {
			workBuf[workBufIdx] = paths[index];
			index++;
			workBufIdx++;
		}
		index++;
		workBuf[workBufIdx] = L'\0';

		td.absolutePath = workBuf;
		td.originType = ORIGIN_FILE;
		td.state = VIDEO_PRELOAD_PENDING;
		td.url = NULL;
		td.videoId = -1;

		ReturnCodes rc = this->saveTask(&td);
		if (rc != VENCE_OK) {
			this->api->sendVenceCode(rc);
			return;
		}

		workBufIdx = 0;
	}

	this->startWorker();
}
void VenceLoader::handleFilesDropA(const char* paths){
	if (!paths || *paths == '\0') {
		return;
	}

	size_t totalBytes = 0;
	while (paths[totalBytes] != '\0') {
		totalBytes += strlen(paths + totalBytes) + 1;
	}
	totalBytes += 1;

	int wideLen = MultiByteToWideChar(CP_ACP, 0, paths, (int)(totalBytes), nullptr, 0);
	if (wideLen <= 0) {
		return;
	}

	WCHAR* wPaths = (WCHAR*)malloc(wideLen*sizeof(WCHAR));
	if(wPaths == NULL){
		this->api->sendVenceCode(VENCE_NO_MEMORY);
		return;
	}

	MultiByteToWideChar(CP_ACP, 0, paths, (int)(totalBytes), wPaths, wideLen);

	this->handleFilesDropW(wPaths);
	free(wPaths);
	return;
}
ReturnCodes VenceLoader::handleInputURLs(BSTR urls, UINT urlsLen){
	if(urls == NULL || urlsLen == 0){return VENCE_BAD_INPUT;}
	
	TaskData td;
	td.originType = ORIGIN_URL;
	td.state = VIDEO_DOWNLOAD_PENDING;
	td.absolutePath = NULL;
	td.videoId = -1;

	UINT index = 0;
	UINT start;

	while(index < urlsLen && urls[index] != L'\n'){
		start = index;
		while(index < urlsLen && urls[index] != L'\n'){
			index++;
		}
		if(index == urlsLen || urls[index] != L'\n'){
			std::wstring out = L"index == urlsLen || urls[index] != L'\\n'";
			OutputDebugStringW(out.c_str());
			return VENCE_BAD_INPUT;
		}
		
		urls[index] = L'\0';
		td.url = (WCHAR*)(urls+start);

		ReturnCodes rc = this->saveTask(&td);
		if(rc != VENCE_OK){
			std::wstring out = L"rc from saveTask != VENCE_OK";
			OutputDebugStringW(out.c_str());
			return rc;
		}

		index++;
	}
	
	this->startWorker();
	return VENCE_OK;
}
ReturnCodes VenceLoader::handleInputPaths(BSTR paths, UINT pathsLen){
	if(paths == NULL || pathsLen == 0){return VENCE_BAD_INPUT;}
	
	TaskData td;
	td.originType = ORIGIN_FILE;
	td.state = VIDEO_PRELOAD_PENDING;
	td.url = NULL;
	td.videoId = -1;

	UINT index = 0;
	UINT bufIndex = 0;
	WCHAR workBuf[MAX_NT_PATH];
	while(index < pathsLen && paths[index] != L'\n'){
		while(bufIndex < MAX_NT_PATH && index < pathsLen && paths[index] != L'\n'){
			workBuf[bufIndex] = paths[index];
			index++;
			bufIndex++;
		}
		index++;
		if(bufIndex == MAX_NT_PATH || bufIndex == 0){
			bufIndex = 0;
			return VENCE_BAD_INPUT;
		}
		workBuf[bufIndex] = L'\0';
		td.absolutePath = workBuf;

		ReturnCodes rc = saveTask(&td);
		if(rc != VENCE_OK){
			return rc;
		}
		bufIndex = 0;
	}
	
	this->startWorker();
	return VENCE_OK;
}

ReturnCodes VenceLoader::saveTask(TaskData* td){
	INT64 updatedAt;
	int dbStatus = this->db->saveVideoTask(td, &updatedAt);

	std::wstring out = L"dbStatus: " + std::to_wstring(dbStatus);
	OutputDebugStringW(out.c_str());

	ReturnCodes rc = mapDBCodes(dbStatus);

	out = L"vence code: " + std::to_wstring(rc);
	OutputDebugStringW(out.c_str());

	if(dbStatus == DB_OK){
		this->orderPushNewUploadTask(td, updatedAt);
	}
	return mapDBCodes(dbStatus);
}

void VenceLoader::setTrackUpload(bool track){
	this->track_upload = track;
}

VenceLoader::VenceLoader(VenceDB* db, VenceAPI* api){
	this->db = db;
	this->api = api;
}
VenceLoader::~VenceLoader(){}