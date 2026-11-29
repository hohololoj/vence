#include "win_prelude.h"
#include "vence.version.hpp"
#include <winhttp.h>
#include <string>
#include <shellapi.h>
#include "miniz/miniz.h"
#include "HTTPLoader.hpp"
#include "api.hpp"
#include "returnCodes.hpp"

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "Shell32.lib")

static INT64 lastPercents = -1;
static UINT64 lastTick = 0;
static UINT64 totalDownloaded = 0;
static INT64 speed = 0;
static UINT64 lastDownloaded = 0;

inline ReturnCodes mapMiniZError(int errCode){
	switch (errCode) {
        case MZ_ZIP_ALLOC_FAILED:
            return VENCE_NO_MEMORY;

        case MZ_ZIP_FILE_READ_FAILED:
        case MZ_ZIP_FILE_SEEK_FAILED:
            return VENCE_FILE_NOT_ACCESSIBLE; 

        case MZ_ZIP_NOT_AN_ARCHIVE:
        case MZ_ZIP_INVALID_HEADER_OR_CORRUPTED:
        case MZ_ZIP_FAILED_FINDING_CENTRAL_DIR:
        case MZ_ZIP_UNSUPPORTED_FEATURE:
        case MZ_ZIP_TOO_MANY_FILES:
        default:
            return VENCE_ARCHIVE_CORRUPTED; 
    }
}

UINT64 HTTPLoader::ZipReadCallback(void *pOpaque, UINT64 file_ofs, void *pBuf, size_t n) {
	HANDLE hReadFile = (HANDLE)pOpaque;
	LARGE_INTEGER li;
	li.QuadPart = file_ofs;
	if (!SetFilePointerEx(hReadFile, li, NULL, FILE_BEGIN)) {
		return 0;
	}

	DWORD bRead = 0;
	if (!ReadFile(hReadFile, pBuf, (DWORD)n, &bRead, NULL)) {
		return 0;
	}

	return (size_t)bRead;
}
UINT64 HTTPLoader::ZipWriteCallback(void *pOpaque, UINT64 file_ofs, const void *pBuf, size_t n) {
	HANDLE hWriteFile = (HANDLE)pOpaque;
	DWORD bWrote = 0;

	if (!WriteFile(hWriteFile, pBuf, (DWORD)n, &bWrote, NULL)) {
		return 0;
	}

	return (size_t)bWrote;
}

ReturnCodes HTTPLoader::processPath(std::wstring path, std::wstring &fileName) {
	const WCHAR *wFileName = fileName.c_str();
	WCHAR section[512];
	int sectionIndex = 0;
	BOOL firstSkipped = FALSE;
	int index = 0;
	int fileNameLen = fileName.length();

	section[0] = L'\0';
	while (index < fileNameLen) {

		while (index < fileNameLen && wFileName[index] != L'\\' && wFileName[index] != L'/') {
			section[sectionIndex] = wFileName[index];
			sectionIndex++;
			index++;
		}
		section[sectionIndex] = L'\0';
		index++;

		if (!firstSkipped) {
			sectionIndex = 0;
			firstSkipped = TRUE;
			section[sectionIndex] = L'\0';
			continue;
		}

		if (index >= fileNameLen) {
			break;
		}

		path += section;
		path += L"\\";
		if(!CreateDirectoryW(path.c_str(), NULL)){
			if(GetLastError() != ERROR_ALREADY_EXISTS){
				return mapGetLastError();
			}
		}

		sectionIndex = 0;
	}

	path += section;
	fileName = path;
	return VENCE_OK;
}

HTTPLoader::HTTPLoader(){};
HTTPLoader::~HTTPLoader() {
	if (this->hRequest) {
		WinHttpCloseHandle(this->hRequest);
	}
	if (this->hConnection) {
		WinHttpCloseHandle(this->hConnection);
	}
	if (this->hSession) {
		WinHttpCloseHandle(this->hSession);
	}	
};

ReturnCodes HTTPLoader::createSession(const WCHAR *appName) {

	WINHTTP_CURRENT_USER_IE_PROXY_CONFIG ieConf = {0};
	this->hSession = NULL;

	if (WinHttpGetIEProxyConfigForCurrentUser(&ieConf)) {
		if (ieConf.lpszProxy != NULL) {
			this->hSession = WinHttpOpen(appName, WINHTTP_ACCESS_TYPE_NAMED_PROXY, ieConf.lpszProxy, ieConf.lpszProxyBypass ? ieConf.lpszProxyBypass : WINHTTP_NO_PROXY_BYPASS, 0);
		}
		if (ieConf.lpszAutoConfigUrl) {
			GlobalFree(ieConf.lpszAutoConfigUrl);
		}
		if (ieConf.lpszProxy) {
			GlobalFree(ieConf.lpszProxy);
		}
		if (ieConf.lpszProxyBypass) {
			GlobalFree(ieConf.lpszProxyBypass);
		}
	}

	if (!this->hSession) {
		this->hSession = WinHttpOpen(appName, WINHTTP_ACCESS_TYPE_NO_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	}

	if (!this->hSession) {
		return mapGetLastError();
	}
	return VENCE_OK;
}
ReturnCodes HTTPLoader::createConnection(const WCHAR *url_only_domain) {
	this->hConnection = WinHttpConnect(this->hSession, url_only_domain, INTERNET_DEFAULT_HTTPS_PORT, 0);
	if (!this->hConnection) {
		return mapGetLastError();
	}
	return VENCE_OK;
}
ReturnCodes HTTPLoader::specifyURL(const WCHAR *url_part, const WCHAR *method) {
	this->hRequest = WinHttpOpenRequest(this->hConnection, method, url_part, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
	if (!this->hRequest) {
		return mapGetLastError();
	}

	DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
	if (!WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy))) {
		return mapGetLastError();
	}

	return VENCE_OK;
}
ReturnCodes HTTPLoader::sendRequest() { 
	if(!WinHttpSendRequest(this->hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)){
		return mapGetLastError();
	}
	return VENCE_OK;
}
ReturnCodes HTTPLoader::loadVersionResponse(char *buf) {
	BOOL bResult = WinHttpReceiveResponse(this->hRequest, NULL);
	if (!bResult) {
		return mapGetLastError();
	}

	DWORD statusCode = 0;
	DWORD dwSize = (DWORD)sizeof(statusCode);

	if(!WinHttpQueryHeaders(
		this->hRequest,
		WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX,
		&statusCode,
		&dwSize,
		WINHTTP_NO_HEADER_INDEX
	)){
		return mapGetLastError();
	}

	if (statusCode != 200) {
		return mapFailedForeignHTTPCode(statusCode);
	}

	DWORD bufSize = 64 * 1024;
	DWORD bufIndex = 0;
	BYTE *lBuf = (BYTE *)malloc(bufSize);
	DWORD dwDownloaded = 0;
	if (lBuf == NULL) {
		return VENCE_NO_MEMORY;
	}

	do {

		dwSize = 0;

		if (!WinHttpQueryDataAvailable(this->hRequest, &dwSize)) {
			ReturnCodes rc = mapGetLastError();
			free(lBuf);
			return rc;
		}

		if (dwSize == 0) {
			break;
		}

		if (bufIndex + dwSize >= bufSize) {

			int mult;
			for (mult = 2; mult < 10; mult++) {
				if (mult * bufSize > bufIndex + dwSize) {
					break;
				}
			}
			if (mult == 10) {
				free(lBuf);
				return VENCE_HTTP_INVALID_RESPONSE;
			}

			BYTE *newBuf = (BYTE *)realloc(lBuf, bufSize * mult);
			if (newBuf == NULL) {
				free(lBuf);
				return VENCE_NO_MEMORY;
			}

			lBuf = newBuf;
			bufSize *= mult;
		}

		if (!WinHttpReadData(this->hRequest, lBuf + bufIndex, dwSize, &dwDownloaded)) {
			ReturnCodes rc = mapGetLastError();
			free(lBuf);
			return rc;
		}

		bufIndex += dwDownloaded;

	} while (dwSize > 0);

	lBuf[bufIndex] = '\0';

	char *ptr = strstr((char *)lBuf, "<updated>");
	if (ptr == NULL) {
		free(lBuf);
		return VENCE_HTTP_INVALID_RESPONSE;
	}
	char* valEnd = strstr(ptr+9, "</updated>");
	if(valEnd == NULL || (valEnd - ptr) < 19){
		free(lBuf);
		return VENCE_HTTP_INVALID_RESPONSE;
	}

	memcpy(buf, ptr + 9, 10);
	buf[10] = '\0';

	free(lBuf);

	return VENCE_OK;
}
ReturnCodes HTTPLoader::loadInFile(WCHAR *fullFileName, INT64 total, LoadInFileProgressCallback cb) {
	HANDLE hFile = CreateFileW(fullFileName, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hFile == INVALID_HANDLE_VALUE) {
		return mapGetLastError();
	}

	BYTE *buf = (BYTE *)malloc(64 * 1024);
	if (buf == NULL) {
		CloseHandle(hFile);
		return VENCE_NO_MEMORY;
	}

	DWORD bRecvd = 0;
	DWORD bWrote = 0;
	DWORD totalStepWrote = 0;
	INT64 downloaded = 0;
	bool cancelled = false;

	do {

		if (!WinHttpReadData(this->hRequest, buf, 64 * 1024, &bRecvd)) {
			ReturnCodes rc = mapGetLastError();
			DeleteFileW(fullFileName);
			free(buf);
			CloseHandle(hFile);
			return rc;
		}

		if (bRecvd == 0) {
			break;
		}

		while (totalStepWrote < bRecvd) {
			if (!WriteFile(hFile, buf + totalStepWrote, (bRecvd - totalStepWrote), &bWrote, NULL)) {
				ReturnCodes rc = mapGetLastError();
				DeleteFileW(fullFileName);
				free(buf);
				CloseHandle(hFile);
				return rc;
			}
			totalStepWrote += bWrote;
		}

		downloaded += bRecvd;
		totalStepWrote = 0;
		bool stop = cb(downloaded, total);
		if(stop){
			cancelled = true;
			CloseHandle(hFile);
			hFile = INVALID_HANDLE_VALUE;
			DeleteFileW(fullFileName);
			break;
		}

	} while (bRecvd > 0);

	free(buf);
	if(hFile != INVALID_HANDLE_VALUE){CloseHandle(hFile);}

	if (total >= 0 && downloaded != total) {
		DeleteFileW(fullFileName);
		if(cancelled){
			return VENCE_OK;
		}
		return VENCE_HTTP_CONNECTION_FAILED;
	}

	return VENCE_OK;
}
ReturnCodes HTTPLoader::loadResponse() {

	BOOL bResult = WinHttpReceiveResponse(this->hRequest, NULL);
	if (!bResult) {
		return mapGetLastError();
	}

	DWORD statusCode = 0;
	DWORD dwSize = (DWORD)sizeof(statusCode);

	if(!WinHttpQueryHeaders(this->hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &dwSize, WINHTTP_NO_HEADER_INDEX)){
		return mapGetLastError();
	}

	if (statusCode != 200) {
		std::cout << "Status Code: " << statusCode << std::endl;
		return mapFailedForeignHTTPCode(statusCode);
	}

	return VENCE_OK;
}
void HTTPLoader::resetSession() {
	if (this->hRequest) {
		WinHttpCloseHandle(this->hRequest);
		this->hRequest = NULL;
	}
	if (this->hConnection) {
		WinHttpCloseHandle(this->hConnection);
		this->hConnection = NULL;
	}
}
INT64 HTTPLoader::getContentSize() {
	INT64 totalSize = 0;
	DWORD size = (DWORD)sizeof(totalSize);

	if (!WinHttpQueryHeaders(this->hRequest, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER64, WINHTTP_HEADER_NAME_BY_INDEX, &totalSize, &size, WINHTTP_NO_HEADER_INDEX)) {
		return -1;
	}

	return totalSize;
}
ReturnCodes HTTPLoader::extractArchiveToParentFolder(std::wstring &path, const WCHAR* archiveName) {
	std::wstring fullFileName = path + archiveName;

	HANDLE hZip = CreateFileW(fullFileName.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hZip == INVALID_HANDLE_VALUE) {
		return VENCE_COULDNT_CREATE_FILE;
	}

	LARGE_INTEGER zipSize;
	GetFileSizeEx(hZip, &zipSize);

	mz_zip_archive zip = {};
	zip.m_pRead = &HTTPLoader::ZipReadCallback;
	zip.m_pIO_opaque = hZip;

	if (!mz_zip_reader_init(&zip, zipSize.QuadPart, 0)) {
		ReturnCodes rc = mapMiniZError(mz_zip_get_last_error(&zip));
		CloseHandle(hZip);
		return rc;
	}

	WCHAR* wFileName = (WCHAR *)malloc(512 * sizeof(WCHAR));
	if (wFileName == NULL) {
		mz_zip_reader_end(&zip);
		CloseHandle(hZip);
		return VENCE_NO_MEMORY;
	}

	UINT count = mz_zip_reader_get_num_files(&zip);

	std::wstring fullOutFileName;
	fullOutFileName.reserve(32768);

	for (UINT i = 0; i < count; i++) {
		mz_zip_archive_file_stat stat;
		if (!mz_zip_reader_file_stat(&zip, i, &stat)) {
			continue;
		}

		if (MultiByteToWideChar(CP_UTF8, 0, stat.m_filename, -1, wFileName, 512) == 0) {
			mz_zip_reader_end(&zip);
			free(wFileName);
			CloseHandle(hZip);
			return VENCE_ARCHIVE_CORRUPTED;
		}

		fullOutFileName = wFileName;
		ReturnCodes rc = this->processPath(path, fullOutFileName);
		if(rc != VENCE_OK){
			mz_zip_reader_end(&zip);
			free(wFileName);
			CloseHandle(hZip);
			return rc;
		}

		if (stat.m_is_directory) {
			if (fullOutFileName != path) {
				if(!CreateDirectoryW(fullOutFileName.c_str(), NULL)){
					if(GetLastError() != ERROR_ALREADY_EXISTS){
						ReturnCodes rc = mapGetLastError();
						mz_zip_reader_end(&zip);
						free(wFileName);
						CloseHandle(hZip);
						return rc;
					}
				}
			}
			continue;
		}

		HANDLE hWriteFile = CreateFileW(fullOutFileName.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		if (hWriteFile != INVALID_HANDLE_VALUE) {
			if(!mz_zip_reader_extract_to_callback(&zip, i, &HTTPLoader::ZipWriteCallback, hWriteFile, NULL)){
				ReturnCodes rc = mapMiniZError(mz_zip_get_last_error(&zip));
				mz_zip_reader_end(&zip);
				free(wFileName);
				CloseHandle(hZip);
				CloseHandle(hWriteFile);
				return rc;
			}
			CloseHandle(hWriteFile);
		}
		else{
			ReturnCodes rc = mapGetLastError();
			mz_zip_reader_end(&zip);
			free(wFileName);
			CloseHandle(hZip);
			return rc;
		}
	}

	mz_zip_reader_end(&zip);
	CloseHandle(hZip);
	free(wFileName);
	return VENCE_OK;
}
ReturnCodes HTTPLoader::moveFileW(const WCHAR *oldName, const WCHAR *newName) {
	if (!MoveFileW(oldName, newName)) {
		return mapGetLastError();
	}
	return VENCE_OK;
}
ReturnCodes HTTPLoader::deleteFolderWithData(std::wstring path) {
	while (!path.empty() && (path.back() == L'\\' || path.back() == L'/')) {
		path.pop_back();
	}
	path.push_back(L'\0');

	SHFILEOPSTRUCTW fop = {};
	fop.wFunc = FO_DELETE;
	fop.pFrom = path.c_str();
	fop.fFlags = FOF_NOCONFIRMATION | FOF_NOERRORUI | FOF_SILENT;
	int resCode = SHFileOperationW(&fop);

	if(resCode != 0){
		std::wstring out = L"Shell file operation error, errCode: " + std::to_wstring(resCode);
		OutputDebugStringW(out.c_str());
		return VENCE_COULDNT_DELETE_FOLDER;
	}
	return VENCE_OK;
}
ReturnCodes HTTPLoader::writeVersionFile(std::wstring path, char *version) {

	HANDLE hFile = CreateFileW((path + L"version").c_str(), GENERIC_WRITE, NULL, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE) {
		return mapGetLastError();
	}

	if (!WriteFile(hFile, version, 11, NULL, NULL)) {
		ReturnCodes rc = mapGetLastError();
		CloseHandle(hFile);
		return rc;
	}

	CloseHandle(hFile);
	return VENCE_OK;
}

int getFfmpegVersion(char* version) { //буфер char[11]
	std::wstring appName = L"Vence/";
	appName += VENCE_VERSION_W;

	HTTPLoader loader;
	int status = loader.createSession(appName.c_str());
	if (!status) {
		std::cout << "FAIL";
		return 1;
	}

	status = loader.createConnection(L"github.com");
	if (!status) {
		std::cout << "FAIL";
		return 1;
	}

	status = loader.specifyURL(L"/BtbN/FFmpeg-Builds/releases.atom", L"GET");
	if (!status) {
		std::cout << "FAIL";
		return 1;
	}

	status = loader.sendRequest();
	if (!status) {
		std::cout << "FAIL sendRequest()";
		return 1;
	}

	status = loader.loadVersionResponse(version);
	if (!status) {
		std::cout << "FAIL loadResonse()";
		return 1;
	}

	return 1;
}

int downloadYtDlp() {
	
	return 0;
}
int downloadWhisper() {

	return 0;
}