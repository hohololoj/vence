#pragma once
#include "win_prelude.h"
#include <winhttp.h>
#include <string>
#include "returnCodes.hpp"

class API;

typedef bool (*LoadInFileProgressCallback)(INT64 downloaded, INT64 total);

class HTTPLoader {
		
	private:

		HINTERNET hSession = NULL;
		HINTERNET hConnection = NULL;
		HINTERNET hRequest = NULL;

		static UINT64 ZipReadCallback(void* pOpaque, UINT64 file_ofs, void* pBuf, size_t n);
		static UINT64 ZipWriteCallback(void* pOpaque, UINT64 file_ofs, const void* pBuf, size_t n);

		ReturnCodes processPath(std::wstring path, std::wstring& fileName); //path Должен оканчиваться на слэш

	public:

		HTTPLoader();
		~HTTPLoader();

		ReturnCodes createSession(const WCHAR* appName); // appName - userAgent
		ReturnCodes createConnection(const WCHAR* url_only_domain);
		ReturnCodes specifyURL(const WCHAR* url_part, const WCHAR* method);
		ReturnCodes sendRequest();
		ReturnCodes loadVersionResponse(char* buf);
		ReturnCodes loadInFile(WCHAR* fullFileName, INT64 total, LoadInFileProgressCallback cb);
		ReturnCodes loadResponse();
		void resetSession();
		INT64 getContentSize();
		ReturnCodes extractArchiveToParentFolder(std::wstring& path, const WCHAR* archiveName); //path должен заканчиваться на слэш
		ReturnCodes moveFileW(const WCHAR* oldName, const WCHAR* newName);
		ReturnCodes deleteFolderWithData(std::wstring path);
		ReturnCodes writeVersionFile(std::wstring path, char* version);
};