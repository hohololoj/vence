#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <winsock2.h>
#include <windows.h>
#include <objbase.h>
#include <string>

// --- Shell / COM диалоги ---
#include <shobjidl.h>   // IFileOpenDialog, IShellItem, SIGDN_*, CLSID_FileOpenDialog
#include <shlobj.h>     // DROPFILES, DragQueryFile

#define WM_APP_POST_JSON (WM_APP + 201)

template<typename T>
inline T min(T a, T b){return a < b ? a : b;}

inline bool dirExists(const std::wstring& path){
	DWORD attrs = GetFileAttributesW(path.c_str());
	return (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0);
}
inline bool fileExists(const std::wstring& path){
	DWORD attrs = GetFileAttributesW(path.c_str());
	return (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_DIRECTORY) == 0);
}