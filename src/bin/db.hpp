#include "win_prelude.h"
#include "sqlite3.h"
#include <string>

#define MAX_FILE_EXTENSION_CHARS 16
#define MAX_FILE_NAME_CHARS 256
#define MAX_TAG_NAME_CHARS 257
#define MAX_NOTE_LENGTH 1025

#define SORT_DESC 1
#define SORT_ASC 2

#define ORIGIN_FILE 1
#define ORIGIN_URL 2

#define DB_OK 0
#define DB_FAILED_TO_OPEN 1
#define DB_FAILED_TO_MIGRATE 2
#define DB_NOT_FOUND 3
#define DB_UNEXPECTED_NULL_VALUE 4
#define DB_GENERAL_FAIL 5
#define DB_NO_MEM 6
#define DB_NOT_UNIQUE 7
#define DB_NO_SPACE 8
#define DB_BAD_INPUT 9
#define DB_BUSY 10
#define DB_CORRUPT 11
#define DB_CONSTRAINT 12
#define DB_READ_ONLY 13
#define DB_MISUSE 14
#define DB_TOO_BIG 15
#define DB_NO_FOREIGN_KEY 16
#define DB_TAG_NOT_EXISTS 17
#define DB_NOTE_NOT_EXISTS 18
#define DB_SETTINGS_NOT_FOUND 19

#define VIDEO_EMPTY_STATE -1
#define VIDEO_PRELOADING_STATE 0
#define VIDEO_PRELOADED_STATE 1
#define VIDEO_PRELOAD_STATE_FAIL 2
#define VIDEO_DONE 3
#define VIDEO_PREVIEW_LOAD_PENDING 4
#define VIDEO_PREVIEW_LOAD_OK 5
#define VIDEO_PREVIEW_LOAD_FAIL 6
#define VIDEO_META_LOAD_PENDING 7
#define VIDEO_META_LOAD_OK 8
#define VIDEO_META_LOAD_FAIL 9
#define VIDEO_DOWNLOAD_ERROR 10
#define VIDEO_DOWNLOAD_PENDING 11
#define VIDEO_DOWNLOADING 12
#define VIDEO_DOWNLOADED 13
#define VIDEO_PRELOAD_PENDING 14

#define VIDEO_EMPTY_ERROR -1

#pragma once

struct TagEntity{
	INT64 id;
	CHAR name[MAX_TAG_NAME_CHARS];
	DWORD bName;
	INT64 created_at_sec;
};
struct TagEntityInsert{
	CHAR name[MAX_TAG_NAME_CHARS];
};
struct StaticTag{
	INT64 id;
	INT64 created_at;
	char name[MAX_TAG_NAME_CHARS];
};
struct DynamicTag{
	INT64 id;
	INT64 created_at;
	INT64 bName;
};

struct DBSettings{
	const WCHAR* dbFileName;
};


struct TaskData{
	INT64 videoId;
	WCHAR* absolutePath;
	WCHAR* url;
	int originType;
	int state;
};
struct LoaderSettings{
	int maxVideoHeight;
};
struct DownloadVideo{
	INT64 id;
	WCHAR* url;
};
struct LoadVideo{
	INT64 id;
	WCHAR* absolutePath;
};
struct PreloadVideo{
	WCHAR name[MAX_FILE_NAME_CHARS+1];
	WCHAR fileExtension[MAX_FILE_EXTENSION_CHARS+1];
	INT64 state;
	int origin_type;
	WCHAR* absolutePath;
	WCHAR* url;
};
struct PreloadVideoURL{
	int originStartIdx;
	int originEndIdx;
};
struct StreamVideoInfo{
	INT64 file_size_bytes;
	int is_encrypted;
	char fileExtension[MAX_FILE_EXTENSION_CHARS+1];
};
struct UploadStateInfo{
	int has_preview;
	int has_meta;
	int is_encrypted;
};

struct Video{
	INT64 id;
	char name[MAX_FILE_NAME_CHARS+1];
	int origin_type;
	char* absolute_path;
	char* url;
	char file_extension[MAX_FILE_EXTENSION_CHARS+1];
	INT64 file_size_bytes;
	INT64 duration_ms;
	int has_preview;
	int has_meta;
	int state;
	int error;
	int error_type;
	int codec;
	int recode_recommended;
	int is_encrypted;
	INT64 updated_at;
};
struct SetVideoMeta{
	INT64* tagIds;
	INT64* noteIds;
	INT64 videoId;
	UINT cTags;
	UINT cNotes;
	UINT bName;
	const char* name;
};
struct SetVideoFileInfo{
	INT64 id;
	WCHAR name[MAX_FILE_NAME_CHARS+1];
	WCHAR fileExtension[MAX_FILE_EXTENSION_CHARS+1];
};

struct Note{
	INT64 id;
	INT64 created_at;
	int bText;
	char text[MAX_NOTE_LENGTH];
};
struct DynamicNote{
	INT64 id;
	INT64 created_at;
	int cText;
};

struct SettingsDBView{
	INT64 mask1;
	int maxVideoResolution;
};

class VenceDB{
	private:

		sqlite3* db = NULL;
		int migrate();
		int mapSQLiteErr(int errCode);
		CRITICAL_SECTION* cs;
		
	public:
	
		VenceDB();
		~VenceDB();

		int init(DBSettings* dbSettings, bool migrate = true);
		int getTagsById(INT64 id, TagEntity* tag);
		int getTagsCount(INT64* cTags);
		int insertTags(TagEntityInsert* tag, INT64* insertedId);
		int getTagsListSortAlphabet(int sortValue, std::string& searchStr, std::string& buf);
		int getTagsListSortDate(int sortValue, std::string& searchStr, std::string& buf);
		int updateTagsById(TagEntity* tag);
		int deleteTagById(INT64 id);
		int searchTagsByName(const char* name, TagEntity** te, INT64* cTags);
		int tagExists(const char* tag);

		int saveVideoTask(TaskData* td, INT64* updatedAt);
		int getLoaderSettings(LoaderSettings* ls);
		int getVideoToDownload(DownloadVideo* dv);
		int getVideoToLoad(LoadVideo* lv);
		int hasPendingTask(bool* hasPendingTask);
		int setVideoPath(INT64 videoId, const WCHAR* path);
		int deleteVideoById(INT64 videoId);
		int setVideoFileInfo(SetVideoFileInfo* svfi);
		int preloadVideo(PreloadVideo* pv);
		int preloadVideosFromURL(PreloadVideoURL* pvu, int pushed, WCHAR* urls);
		int updateVideoState(INT64 id, INT64 state, int error, INT64 error_code);
		int updateVideoFileInfo(INT64 id, char name[], char extension[], INT64 bFileSize);
		int getUploadingVideos(INT64* cVideos, Video** videosBuf);
		int getErrorVideos(INT64* cVideos, BYTE** buf);
		int hasVideoToDownload(bool* hasVideoToDownload);
		int updateVideoSize(INT64 id, INT64 bSize);
		int getVideoStreamInfo(INT64 id, StreamVideoInfo** svi);
		int setVideoDuration(INT64 id, INT64 duration);
		int setHasPreview(INT64 id, bool has_preview);
		int getVideoUploadStateInfo(INT64 id, UploadStateInfo** usi);
		int getVideoById(INT64 id, Video** v);
		int setVideoMeta(SetVideoMeta* svm);
		int getVideoNotes(INT64 videoId, BYTE** buf, INT64* cNotes, size_t* minLength); //[header DynamicNote 24 байта][text динамически]
		int getVideoTags(INT64 videoId, BYTE** buf, INT64* cTags, size_t* minLength); //[header DynamicTag 24 байта][text динамически + 7 & ~7]

		int insertNote(const char* text, INT64* returnId);
		int getNoteByID(INT64 id, Note* n);
		int deleteNote(INT64 id);
		int batchDeleteNote(INT64* id, INT64 cNotes);
		int editNote(INT64 id, const char* text, UINT bText);

		int getSettings(SettingsDBView* sdbv);
		int updateSettings(SettingsDBView* sdbv);
		int getMaxVideoResolution(int* maxVideoResolution);
};