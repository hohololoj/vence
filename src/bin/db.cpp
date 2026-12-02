#include "win_prelude.h"
#include "db.hpp"
#include "sqlite3.h"
#include <malloc.h>
#include <string>

#define prepare(stmt, sql) sqlite3_prepare_v2(this->db, sql, -1, &stmt, NULL)
#define begin() sqlite3_exec(this->db, "BEGIN IMMEDIATE", NULL, NULL, NULL)
#define commit() sqlite3_exec(this->db, "COMMIT", NULL, NULL, NULL)
#define rollback() sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL)

VenceDB::VenceDB(){}
VenceDB::~VenceDB(){}

int VenceDB::mapSQLiteErr(int errCode){
    int base = errCode & 0xFF;

    switch(base){
		case SQLITE_DONE:
        case SQLITE_OK: {return DB_OK;}

        case SQLITE_NOMEM: {return DB_NO_MEM;}

        case SQLITE_FULL: {return DB_NO_SPACE;}

        case SQLITE_READONLY: {return DB_READ_ONLY;}

        case SQLITE_CORRUPT:
        case SQLITE_NOTADB: {return DB_CORRUPT;}

        case SQLITE_CANTOPEN: {return DB_FAILED_TO_OPEN;}

        case SQLITE_MISUSE: {return DB_MISUSE;}

        case SQLITE_BUSY:
        case SQLITE_LOCKED: {return DB_BUSY;}

        case SQLITE_CONSTRAINT: {
            switch(errCode){
                case SQLITE_CONSTRAINT_NOTNULL: {return DB_UNEXPECTED_NULL_VALUE;}
                case SQLITE_CONSTRAINT_UNIQUE:
                case SQLITE_CONSTRAINT_PRIMARYKEY: {return DB_NOT_UNIQUE;}
				case SQLITE_CONSTRAINT_FOREIGNKEY: {return DB_NO_FOREIGN_KEY;}
                default: {return DB_CONSTRAINT;}
            }
        }

        default: {return DB_GENERAL_FAIL;}
    }
}

int VenceDB::init(DBSettings* dbSettings){
	if(sqlite3_open16(dbSettings->dbFileName, &db) != SQLITE_OK){
		return DB_FAILED_TO_OPEN;
	}
	if(sqlite3_extended_result_codes(this->db, 1) != SQLITE_OK){
		return DB_FAILED_TO_OPEN;
	}
	if(sqlite3_busy_timeout(db, 5000) != SQLITE_OK){
		return DB_FAILED_TO_OPEN;
	}
	if(sqlite3_exec(this->db, "PRAGMA foreign_keys = ON", NULL, NULL, NULL) != SQLITE_OK){
		return DB_FAILED_TO_OPEN;
	}
	return this->migrate();
}
int VenceDB::migrate(){

	//таблица Tags
	int status = sqlite3_exec(
		this->db, 
		"CREATE TABLE IF NOT EXISTS Tags("
		"id INTEGER PRIMARY KEY,"
		"tag TEXT UNIQUE NOT NULL,"
		"created_at INTEGER DEFAULT (unixepoch())"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	//таблица Videos
	status = sqlite3_exec(
		this->db,
		"CREATE TABLE IF NOT EXISTS Videos("
			"id INTEGER PRIMARY KEY,"
			"name TEXT NOT NULL DEFAULT 'Untitled',"
			"origin_type INTEGER NOT NULL,"
			"origin TEXT NOT NULL,"
			"file_extension TEXT NOT NULL,"
			"file_size_bytes INTEGER NOT NULL DEFAULT 0,"
			"has_preview INTEGER NOT NULL DEFAULT 0,"
			"has_meta INTEGER NOT NULL DEFAULT 0,"
			"duration_ms INTEGER,"
			"state INTEGER NOT NULL DEFAULT 0,"
			"error INTEGER NOT NULL DEFAULT 0,"
			"error_type INTEGER,"
			"codec INTEGER DEFAULT 0,"
			"recode_recommended INTEGER DEFAULT 0,"
			"is_encrypted INTEGER NOT NULL DEFAULT 0,"
			"enc_salt BLOB,"
			"enc_iv BLOB,"
			"updated_at INTEGER NOT NULL DEFAULT (unixepoch())"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	//таблица Notes
	status = sqlite3_exec(
		this->db,
		"CREATE TABLE IF NOT EXISTS Notes("
		"id INTEGER PRIMARY KEY,"
		"text TEXT NOT NULL,"
		"created_at INTEGER NOT NULL DEFAULT (unixepoch())"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	//таблица TagVideos
	status = sqlite3_exec(
		this->db,
		"CREATE TABLE IF NOT EXISTS TagVideos("
		"video_id INTEGER NOT NULL,"
		"tag_id INTEGER NOT NULL,"
		"PRIMARY KEY (video_id, tag_id),"
		"FOREIGN KEY (video_id) REFERENCES Videos(id) ON DELETE CASCADE,"
		"FOREIGN KEY (tag_id) REFERENCES Tags(id) ON DELETE CASCADE"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}
	status = sqlite3_exec(this->db, "CREATE INDEX IF NOT EXISTS idx_tagvideos_tag_id ON TagVideos(tag_id)", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	//таблица NoteVideos
	status = sqlite3_exec(
		this->db,
		"CREATE TABLE IF NOT EXISTS NoteVideos("
		"video_id INTEGER NOT NULL,"
		"note_id INTEGER NOT NULL,"
		"PRIMARY KEY (video_id, note_id),"
		"FOREIGN KEY (video_id) REFERENCES Videos(id) ON DELETE CASCADE,"
		"FOREIGN KEY (note_id) REFERENCES Notes(id) ON DELETE CASCADE"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}
	status = sqlite3_exec(this->db, "CREATE INDEX IF NOT EXISTS idx_notevideos_note_id ON NoteVideos(note_id)", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	//таблица Settings
	status = sqlite3_exec(
		this->db,
		"CREATE TABLE IF NOT EXISTS Settings("
		"id INTEGER PRIMARY KEY CHECK(id = 1),"
		"mask1 INTEGER NOT NULL DEFAULT 0,"
		"maxVideoResolution INTEGER NOT NULL DEFAULT 0"
		")",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}
	status = sqlite3_exec(
		this->db,
		"INSERT OR IGNORE INTO Settings VALUES (1, 0, 0)",
		NULL,
		NULL,
		NULL
	);
	if(status != SQLITE_OK){
		return DB_FAILED_TO_MIGRATE;
	}

	return DB_OK;
}

int VenceDB::getTagsById(INT64 id, TagEntity* tag){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT id, tag, created_at FROM TAGS WHERE id = ?1");
	if(status != SQLITE_OK){
		return this->mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return this->mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return DB_NOT_FOUND;
	}

	const unsigned char* nameBuf = NULL;

	tag->id = sqlite3_column_int64(stmt, 0);

	nameBuf = sqlite3_column_text(stmt, 1);
	tag->bName = sqlite3_column_bytes(stmt, 1);
	if(nameBuf == NULL){
		sqlite3_finalize(stmt);
		return DB_UNEXPECTED_NULL_VALUE;
	}

	tag->created_at_sec = sqlite3_column_int64(stmt, 2);
	
	memcpy(tag->name, nameBuf, tag->bName);
	tag->name[tag->bName] = '\0';

	return DB_OK;
}
int VenceDB::getTagsCount(INT64* cTags){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Tags");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return DB_GENERAL_FAIL;
	}

	*cTags = sqlite3_column_int64(stmt, 0);

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::insertTags(TagEntityInsert* tag, INT64* insertedId){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Tags (tag) VALUES(?1) RETURNING id");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag->name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	*insertedId = sqlite3_column_int64(stmt, 0);

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getTagsListSortAlphabet(int sortValue, std::string& searchStr, std::string& buf){
	sqlite3_stmt* stmt;
	buf.reserve(1024*1024);

	std::string sql = ""
		"SELECT "
			"substr(tag, 1, 1) AS letter, "
			"json_group_array("
				"json_object('id', id, 'tag', tag, 'created_at', created_at*1000)"
			") AS tags "
		"FROM Tags "
		"WHERE tag LIKE '%' || ?1 || '%' "
		"GROUP BY letter "
		"ORDER BY letter ";
	sql += (sortValue == SORT_ASC ? "ASC" : "DESC");

	int status = prepare(stmt, sql.c_str());
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, searchStr.c_str(), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	buf = "[";
	int lines = 0;

	while((status = sqlite3_step(stmt)) == SQLITE_ROW){
		const char* letter = (const char*)sqlite3_column_text(stmt, 0);
		int letterLen = sqlite3_column_bytes(stmt, 0);
		if(letter == NULL || letterLen == 0){ continue; }

		const char* jsonLine = (const char*)sqlite3_column_text(stmt, 1);
		int jsonLen = sqlite3_column_bytes(stmt, 1);
		if(jsonLine == NULL || jsonLen == 0){ continue; }

		if(lines != 0){ buf += ","; }

		buf += "{\"key\": \"";
		buf.append(letter, letterLen);
		buf += "\",\"tags\":";
		buf.append(jsonLine, jsonLen);
		buf += "}";

		lines++;
	}
	buf += "]";

	sqlite3_finalize(stmt);
	if(status != SQLITE_DONE){
		buf = sqlite3_errmsg(this->db);
		return mapSQLiteErr(status);
	}

	return DB_OK;
}
int VenceDB::getTagsListSortDate(int sortValue, std::string& searchStr, std::string& buf){
	sqlite3_stmt* stmt;
	buf.reserve(1024*1024);

	std::string sql = ""
		"SELECT "
			"date(created_at, 'unixepoch') AS day, "
			"json_group_array("
				"json_object('id', id, 'tag', tag, 'created_at', created_at * 1000)"
			") AS tags "
		"FROM Tags "
		"WHERE tag LIKE '%' || ?1 || '%' "
		"GROUP BY day "
		"ORDER BY day ";
	sql += (sortValue == SORT_ASC ? "ASC" : "DESC");

	int status = prepare(stmt, sql.c_str());
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, searchStr.c_str(), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	buf = "[";
	int lines = 0;

	while((status = sqlite3_step(stmt)) == SQLITE_ROW){
		const char* date = (const char*)sqlite3_column_text(stmt, 0);
		int dateLen = sqlite3_column_bytes(stmt, 0);
		if(date == NULL || dateLen == 0){ continue; }

		const char* jsonLine = (const char*)sqlite3_column_text(stmt, 1);
		int jsonLen = sqlite3_column_bytes(stmt, 1);
		if(jsonLine == NULL || jsonLen == 0){ continue; }

		if(lines != 0){ buf += ","; }

		buf += "{\"key\": \"";
		buf.append(date, dateLen);
		buf += "\",\"tags\":";
		buf.append(jsonLine, jsonLen);
		buf += "}";
		
		lines++;
	}
	buf += "]";

	sqlite3_finalize(stmt);
	if(status != SQLITE_DONE){
		return status;
	}

	return DB_OK;
}
int VenceDB::updateTagsById(TagEntity* tag){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Tags SET tag = ?1, created_at = unixepoch() WHERE id = ?2");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag->name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 2, tag->id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if(status != SQLITE_DONE){
		return mapSQLiteErr(status);
	}
	if(sqlite3_changes(this->db) == 0){
		return DB_NOT_FOUND;
	}

	return DB_OK;
}
int VenceDB::deleteTagById(INT64 id){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Tags WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_step(stmt);

	sqlite3_finalize(stmt);
	
	if(status == SQLITE_DONE){
		return DB_OK;
	}
	else{
		return mapSQLiteErr(status);
	}
}
int VenceDB::searchTagsByName(const char* name, TagEntity** te, INT64* cTags){
	*cTags = 0;
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Tags WHERE tag LIKE '%' || ?1 || '%'");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	*cTags = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cTags == 0){
		return DB_NOT_FOUND;
	}

	status = prepare(stmt, "SELECT id, tag, created_at FROM Tags WHERE tag LIKE '%' || ?1 || '%'");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	(*te) = (TagEntity*)malloc((*cTags)*sizeof(TagEntity));
	if((*te) == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	INT64 tcTags = 0;
	while((status = sqlite3_step(stmt)) == SQLITE_ROW){

		(*te)[tcTags].id = sqlite3_column_int64(stmt, 0);

		const char* name = (const char*)sqlite3_column_text(stmt, 1);
		int bName = min(sqlite3_column_bytes(stmt, 1), 256);
		memcpy((*te)[tcTags].name, name, bName);
		(*te)[tcTags].name[bName] = '\0';
		(*te)[tcTags].bName = bName;

		(*te)[tcTags].created_at_sec = sqlite3_column_int64(stmt, 2);
		tcTags++;
	}

	sqlite3_finalize(stmt);
	if(status != SQLITE_DONE){
		free(*te);
		(*te) = NULL;
		return mapSQLiteErr(status);
	}

	if(tcTags != *cTags){
		*cTags = tcTags;
	}

	return DB_OK;
}
int VenceDB::tagExists(const char* tag){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT EXISTS(SELECT 1 FROM Tags WHERE tag = ?1)");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){return DB_GENERAL_FAIL;}
		return mapSQLiteErr(status);
	}

	int exists = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	if(exists == TRUE){return DB_OK;}
	else{return DB_NOT_FOUND;}
}

int VenceDB::preloadVideo(PreloadVideo* pv){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Videos (name, file_extension, state, origin_type, origin) VALUES (?1, ?2, ?3, ?4, ?5)");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 1, (pv->name != NULL ? pv->name : L"Untitled"), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_text16(stmt, 2, pv->fileExtension, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 3, pv->state);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 4, pv->origin_type);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 5, pv->origin, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return this->mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::updateVideoState(INT64 id, INT64 state, int error, INT64 error_code){
	sqlite3_stmt* stmt = NULL;

	int status = sqlite3_prepare_v2(
		this->db,
		"UPDATE Videos SET "
			"state = COALESCE(?1, state), "
			"error = COALESCE(?2, error), "
			"error_type = COALESCE(?3, error_type) "
		"WHERE id = ?4",
		-1,
		&stmt,
		NULL
	);
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	if(state == VIDEO_EMPTY_STATE){
		status = sqlite3_bind_null(stmt, 1);
	}
	else{
		status = sqlite3_bind_int64(stmt, 1, state);
	}
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if(error == VIDEO_EMPTY_ERROR){
		status = sqlite3_bind_null(stmt, 2);
	}
	else{
		status = sqlite3_bind_int64(stmt, 2, error);
	}
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if(error_code == VIDEO_EMPTY_ERROR){
		status = sqlite3_bind_null(stmt, 3);
	}
	else{
		status = sqlite3_bind_int64(stmt, 3, error_code);
	}
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 4, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}


	status = sqlite3_step(stmt);
	if(status != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	
	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getUploadingVideos(INT64* cVideos, Video** videosBuf){
	Video* vBufPtr = *videosBuf;
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Videos WHERE state <> ?1 AND error <> 1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, VIDEO_DONE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return DB_GENERAL_FAIL;
	}

	*cVideos = sqlite3_column_int64(stmt, 0);
	if(*cVideos == 0){
		sqlite3_finalize(stmt);
		return DB_OK;
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	vBufPtr = (Video*)malloc(sizeof(Video)* (*cVideos));
	*videosBuf = vBufPtr;
	if(vBufPtr == NULL){
		*cVideos = 0;
		return DB_NO_MEM;
	}

	status = prepare(stmt, "SELECT id, name, file_extension, file_size_bytes, has_preview, has_meta, duration_ms, state, error, error_type, codec, recode_recommended, is_encrypted, updated_at FROM Videos WHERE state <> ?1 AND error <> 1");
	if(status != SQLITE_OK){
		free(vBufPtr);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, VIDEO_DONE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		free(vBufPtr);
		return mapSQLiteErr(status);
	}

	int index = 0;
	while((status = sqlite3_step(stmt)) == SQLITE_ROW){

		vBufPtr[index].id = sqlite3_column_int64(stmt, 0);
		
		const char* name = (const char*)sqlite3_column_text(stmt, 1);
		int bName = sqlite3_column_bytes(stmt, 1);
		if(name){memcpy(vBufPtr[index].name, name, min((UINT64)bName, MAX_FILE_NAME_CHARS*sizeof(char)));}
		vBufPtr[index].name[min(bName/sizeof(char), (UINT64)MAX_FILE_NAME_CHARS)] = '\0';

		const char* ext = (const char*)sqlite3_column_text(stmt, 2);
		int bExt = sqlite3_column_bytes(stmt, 2);
		if(ext){memcpy(vBufPtr[index].file_extension, ext, min((UINT64)bExt, MAX_FILE_EXTENSION_CHARS*sizeof(char)));}
		vBufPtr[index].file_extension[min(bExt/sizeof(char), (UINT64)MAX_FILE_EXTENSION_CHARS)] = '\0';

		vBufPtr[index].file_size_bytes = sqlite3_column_int64(stmt, 3);
		vBufPtr[index].has_preview = sqlite3_column_int(stmt, 4);
		vBufPtr[index].has_meta = sqlite3_column_int(stmt, 5);
		vBufPtr[index].duration_ms = sqlite3_column_int64(stmt, 6);
		vBufPtr[index].state = sqlite3_column_int(stmt, 7);
		vBufPtr[index].error = sqlite3_column_int(stmt, 8);
		vBufPtr[index].error_type = sqlite3_column_int(stmt, 9);
		vBufPtr[index].codec = sqlite3_column_int(stmt, 10);
		vBufPtr[index].recode_recommended = sqlite3_column_int(stmt, 11);
		vBufPtr[index].is_encrypted = sqlite3_column_int(stmt, 12);
		vBufPtr[index].updated_at = sqlite3_column_int64(stmt, 13)*1000;

		index++;
	}
	if(status != SQLITE_DONE){
		status = sqlite3_extended_errcode(this->db);
		free(vBufPtr);
		*videosBuf = NULL;
		*cVideos = 0;
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getVideosToPreload(INT64* cVideos, LoadVideo** lvb){
	sqlite3_stmt* stmt = NULL;
	INT64 records = 0;
	*lvb = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Videos WHERE state = ?1 AND origin_type = ?2 AND error <> 1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_int(stmt, 1, VIDEO_PRELOADING_STATE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_int(stmt, 2, ORIGIN_FILE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	records = sqlite3_column_int64(stmt, 0);
	
	sqlite3_finalize(stmt);
	stmt = NULL;
	
	if(records == 0){
		*cVideos = 0;
		return DB_OK;
	}

	status = prepare(stmt, "SELECT id, origin, origin_type FROM Videos WHERE state = ?1 AND origin_type = ?2 AND error <> 1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, VIDEO_PRELOADING_STATE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_int(stmt, 2, ORIGIN_FILE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	*lvb = (LoadVideo*)malloc(sizeof(LoadVideo)*(records));
	if(*lvb == NULL){
		sqlite3_finalize(stmt);
		*cVideos = 0;
		return DB_NO_MEM;
	}

	int index = 0;

	while((status = sqlite3_step(stmt)) == SQLITE_ROW){

		(*lvb)[index].id = sqlite3_column_int64(stmt, 0);

		const WCHAR* origin = (const WCHAR*)sqlite3_column_text16(stmt, 1);
		if(origin == NULL){
			for(int i = 0; i < index; i++){
				free((*lvb)[i].origin);
			}
			free(*lvb);
			*lvb = NULL;
			*cVideos = 0;
			sqlite3_finalize(stmt);
			return DB_UNEXPECTED_NULL_VALUE;
		}
		int bOrigin = sqlite3_column_bytes16(stmt, 1);

		(*lvb)[index].origin = (WCHAR*)malloc(bOrigin+sizeof(WCHAR));
		if((*lvb)[index].origin == NULL){
			for(int i = 0; i < index; i++){
				free((*lvb)[i].origin);
			}
			free(*lvb);
			*lvb = NULL;
			*cVideos = 0;
			sqlite3_finalize(stmt);
			return DB_NO_MEM;
		}

		memcpy((*lvb)[index].origin, origin, bOrigin);
		(*lvb)[index].origin[bOrigin/sizeof(WCHAR)] = L'\0';

		(*lvb)[index].origin_type = sqlite3_column_int(stmt, 2);

		index++;
	}

	status = mapSQLiteErr(status);
	sqlite3_finalize(stmt);
	if(status != DB_OK){
		for(int i = 0; i < index; i++){
			free((*lvb)[i].origin);
		}
		free(*lvb);
		*cVideos = 0;
		*lvb = NULL;
		return status;
	}
	*cVideos = index;
	return status;
}
int VenceDB::updateVideoSize(INT64 id, INT64 bSize){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET file_size_bytes = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, bSize);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return mapSQLiteErr(status);
}
int VenceDB::getVideoStreamInfo(INT64 id, StreamVideoInfo** svi){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT file_size_bytes, file_extension, is_encrypted FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			return DB_NOT_FOUND;
		}
		return mapSQLiteErr(status);
	}

	*svi = (StreamVideoInfo*)malloc(sizeof(StreamVideoInfo));
	if(*svi == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	(*svi)->file_size_bytes = sqlite3_column_int64(stmt, 0);

	const char* ext = (const char*)sqlite3_column_text(stmt, 1);
	int bExt = sqlite3_column_bytes(stmt, 1);
	memcpy((*svi)->fileExtension, ext, min(16*sizeof(char), (UINT64)bExt));
	(*svi)->fileExtension[min(16ull, bExt/sizeof(char))] = L'\0';

	(*svi)->is_encrypted = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::setVideoDuration(INT64 id, INT64 duration){
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "UPDATE Videos SET duration_ms = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, duration);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::setHasPreview(INT64 id, bool has_preview){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET has_preview = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, (has_preview ? 1 : 0));
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	sqlite3_finalize(stmt);
	
	return DB_OK;
}
int VenceDB::getVideoUploadStateInfo(INT64 id, UploadStateInfo** usi){
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "SELECT has_preview, has_meta, is_encrypted FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	(*usi) = (UploadStateInfo*)malloc(sizeof(UploadStateInfo));
	if(*usi == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	(*usi)->has_preview = sqlite3_column_int(stmt, 0);
	(*usi)->has_meta = sqlite3_column_int(stmt, 1);
	(*usi)->is_encrypted = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getVideoById(INT64 id, Video** v){
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "SELECT id, name, origin_type, origin, file_extension, file_size_bytes, has_preview, has_meta, duration_ms, state, error, error_type, codec, recode_recommended, is_encrypted, updated_at FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			return DB_NOT_FOUND;
		}
		return mapSQLiteErr(status);
	}

	(*v) = (Video*)malloc(sizeof(Video));
	if((*v) == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	(*v)->id = sqlite3_column_int64(stmt, 0);

	const char* name = (const char*)sqlite3_column_text(stmt, 1);
	int bName = sqlite3_column_bytes(stmt, 1);
	memcpy((*v)->name, name, bName);
	(*v)->name[bName] = '\0';

	(*v)->origin_type = sqlite3_column_int(stmt, 2);

	const char* origin = (const char*)sqlite3_column_text(stmt, 3);
	int bOrigin = sqlite3_column_bytes(stmt, 3);
	(*v)->origin = (char*)malloc(bOrigin+1);
	if((*v)->origin == NULL){
		sqlite3_finalize(stmt);
		free(*v);
		(*v) = NULL;
		return DB_NO_MEM;
	}
	if(origin != NULL){
		memcpy((*v)->origin, origin, bOrigin);
	}
	(*v)->origin[bOrigin] = '\0';
	
	const char* file_extension = (const char*)sqlite3_column_text(stmt, 4);
	int bFile_extension = sqlite3_column_bytes(stmt, 4);
	memcpy((*v)->file_extension, file_extension, bFile_extension);
	(*v)->file_extension[bFile_extension] = '\0';

	(*v)->file_size_bytes = sqlite3_column_int64(stmt, 5);
	(*v)->has_preview = sqlite3_column_int(stmt, 6);
	(*v)->has_meta = sqlite3_column_int(stmt, 7);
	(*v)->duration_ms = sqlite3_column_int64(stmt, 8);
	(*v)->state = sqlite3_column_int(stmt, 9);
	(*v)->error = sqlite3_column_int(stmt, 10);
	(*v)->error_type = sqlite3_column_int(stmt, 11);
	(*v)->codec = sqlite3_column_int(stmt, 12);
	(*v)->recode_recommended = sqlite3_column_int(stmt, 13);
	(*v)->is_encrypted = sqlite3_column_int(stmt, 14);
	(*v)->updated_at = sqlite3_column_int64(stmt, 15)*1000;

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::setVideoMeta(SetVideoMeta* svm){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM TagVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = begin();
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		rollback();
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "INSERT INTO TagVideos VALUES(?1, ?2)");;
	if(status != SQLITE_OK){
		rollback();
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		rollback();
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}


	UINT cTags = svm->cTags;
	for(UINT i = 0; i < cTags; i++){
		status = sqlite3_bind_int64(stmt, 2, svm->tagIds[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			return mapSQLiteErr(status);
		}

		if((status = sqlite3_step(stmt)) != SQLITE_DONE){
			int rc = mapSQLiteErr(status);
			sqlite3_finalize(stmt);
			rollback();
			if(rc == DB_NO_FOREIGN_KEY){
				return DB_TAG_NOT_EXISTS;
			}
			return rc;
		}

		status = sqlite3_reset(stmt);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			return mapSQLiteErr(status);
		}
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "INSERT INTO NoteVideos VALUES (?1, ?2)");
	if(status != SQLITE_OK){
		rollback();
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		return mapSQLiteErr(status);
	}

	UINT cNotes = svm->cNotes;
	for(UINT i = 0; i < cNotes; i++){
		status = sqlite3_bind_int64(stmt, 2, svm->noteIds[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			return mapSQLiteErr(status);
		}

		if((status = sqlite3_step(stmt)) != SQLITE_DONE){
			int rc = mapSQLiteErr(status);
			sqlite3_finalize(stmt);
			rollback();
			if(rc == DB_NO_FOREIGN_KEY){
				return DB_NOTE_NOT_EXISTS;
			}
			return rc;
		}

		status = sqlite3_reset(stmt);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			return mapSQLiteErr(status);
		}
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "UPDATE Videos SET name = ?1, has_meta = 1 WHERE id = ?2");
	if(status != SQLITE_OK){
		rollback();
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, svm->name, svm->bName, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		rollback();
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);

	status = commit();
	if(status != SQLITE_OK){
		rollback();
		return mapSQLiteErr(status);
	}
	return DB_OK;
}
int VenceDB::getVideoNotes(INT64 videoId, BYTE** buf, INT64* cNotes, size_t* minLength){
	sqlite3_stmt* stmt = NULL;
	*buf = NULL;
	BYTE* lBuf = NULL;
	*minLength = 0;

	int status = prepare(stmt, "SELECT COUNT(*) FROM NoteVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){return DB_GENERAL_FAIL;}
		return mapSQLiteErr(status);
	}

	*cNotes = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cNotes == 0){
		return DB_OK;
	}

	status = prepare(
		stmt,
		"SELECT n.id, n.text, n.created_at "
		"FROM Notes n "
		"JOIN NoteVideos nv ON n.id = nv.note_id "
		"WHERE nv.video_id = ?1"
	);
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	size_t offset = 0;
	size_t bufLen = sizeof(Note)*10;
	size_t need = 0;

	lBuf = (BYTE*)malloc(bufLen);
	if(lBuf == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	DynamicNote dn;
	while((status = sqlite3_step(stmt)) == SQLITE_ROW){
		dn.id = sqlite3_column_int64(stmt, 0);
		const char* text = (const char*)sqlite3_column_text(stmt, 1);
		dn.cText = min(MAX_NOTE_LENGTH, sqlite3_column_bytes(stmt, 1));
		dn.created_at = sqlite3_column_int64(stmt, 2);

		need = (sizeof(DynamicNote));
		if(offset + need > bufLen){
			BYTE* newBuf = (BYTE*)realloc(lBuf, bufLen*2);
			if(newBuf == NULL){
				free(lBuf);
				sqlite3_finalize(stmt);
				*cNotes = 0;
				return DB_NO_MEM;
			}
			bufLen *= 2;
			lBuf = newBuf;
		}

		memcpy(lBuf + offset, &dn, sizeof(DynamicNote));
		offset += need;

		need = (dn.cText*sizeof(char) + 7) & ~7;
		if(offset + need > bufLen){
			BYTE* newBuf = (BYTE*)realloc(lBuf, bufLen*2);
			if(newBuf == NULL){
				free(lBuf);
				sqlite3_finalize(stmt);
				*cNotes = 0;
				return DB_NO_MEM;
			}
			bufLen *= 2;
			lBuf = newBuf;
		}

		if(text != NULL){
			memcpy(lBuf + offset, text, dn.cText*sizeof(char));
		}
		offset += need;
	}

	if(status != SQLITE_DONE){
		sqlite3_finalize(stmt);
		free(lBuf);
		*cNotes = 0;
		return mapSQLiteErr(status);
	}

	*buf = lBuf;
	*minLength = bufLen;
	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getVideoTags(INT64 videoId, BYTE** buf, INT64* cTags, size_t* minLength){
	sqlite3_stmt* stmt = NULL;
	*buf = NULL;
	*minLength = 0;

	int status = prepare(stmt, "SELECT COUNT(*) FROM TagVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){return DB_GENERAL_FAIL;}
		return mapSQLiteErr(status);
	}

	*cTags = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cTags == 0){
		return DB_OK;
	}

	status = prepare(
		stmt,
		"SELECT t.id, t.tag, t.created_at "
		"FROM Tags t "
		"JOIN TagVideos tv ON t.id = tv.tag_id "
		"WHERE tv.video_id = ?1"
	);
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	size_t bufLen = sizeof(StaticTag)*10;
	BYTE* lBuf = (BYTE*)malloc(bufLen);
	if(lBuf == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	DynamicTag dt;
	size_t offset = 0;
	size_t need = 0;

	while((status = sqlite3_step(stmt)) == SQLITE_ROW){

		need = sizeof(DynamicTag);

		if(need + offset > bufLen){
			BYTE* newBuf = (BYTE*)realloc(lBuf, bufLen*2);
			if(newBuf == NULL){
				free(lBuf);
				sqlite3_finalize(stmt);
				return DB_NO_MEM;
			}
			lBuf = newBuf;
			bufLen *= 2;
		}

		dt.id = sqlite3_column_int64(stmt, 0);
		const char* name = (const char*)sqlite3_column_text(stmt, 1);
		dt.bName = min(sqlite3_column_bytes(stmt, 1), (MAX_TAG_NAME_CHARS-1));
		dt.created_at = sqlite3_column_int64(stmt, 2);

		memcpy(lBuf+offset, &dt, need);
		offset += need;

		need = (dt.bName + 7) & ~7;
		if(need + offset > bufLen){
			BYTE* newBuf = (BYTE*)realloc(lBuf, bufLen*2);
			if(newBuf == NULL){
				free(lBuf);
				sqlite3_finalize(stmt);
				return DB_NO_MEM;
			}
			lBuf = newBuf;
			bufLen *= 2;
		}
		if(dt.bName != 0){
			memcpy(lBuf+offset, name, dt.bName);
		}
		offset += need;
	}

	if(status != SQLITE_DONE){
		free(lBuf);
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	*minLength = bufLen;
	*buf = lBuf;
	return DB_OK;
}

int VenceDB::insertNote(const char* text, INT64* returnId){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Notes (text) VALUES(?1) RETURNING id");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, text, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			return DB_GENERAL_FAIL;
		}
		return mapSQLiteErr(status);
	}

	*returnId = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::getNoteByID(INT64 id, Note* n){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT id, text, created_at FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			return DB_NOT_FOUND;
		}
		return mapSQLiteErr(status);
	}

	n->id = id;
	
	const char* text = (const char*)sqlite3_column_text(stmt, 1);
	n->bText = min(MAX_NOTE_LENGTH, sqlite3_column_bytes(stmt, 1));

	if(text == NULL){
		sqlite3_finalize(stmt);
		return DB_NO_MEM;
	}

	if(n->bText != 0){
		memcpy(n->text, text, n->bText);
	}
	n->text[n->bText] = '\0';

	n->created_at = sqlite3_column_int64(stmt, 2)*1000;

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::deleteNote(INT64 id){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}
	
	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::batchDeleteNote(INT64* ids, INT64 cNotes){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_exec(this->db, "BEGIN", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	for(INT64 i = 0; i < cNotes; i++){
		status = sqlite3_bind_int64(stmt, 1, ids[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
			return mapSQLiteErr(status);
		}
		status = sqlite3_step(stmt);
		if(status != SQLITE_DONE){
			sqlite3_finalize(stmt);
			sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
			return mapSQLiteErr(status);
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	status = sqlite3_exec(this->db, "COMMIT", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
		return mapSQLiteErr(status);
	}
	return DB_OK;
}
int VenceDB::editNote(INT64 id, const char* text, UINT bText){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Notes SET text = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, text, bText, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	const int cChanged = sqlite3_changes(this->db);
	sqlite3_finalize(stmt);
	
	if(cChanged == 0){
		return DB_NOT_FOUND;
	}

	return DB_OK;
}

int VenceDB::getSettings(SettingsDBView* sdbv){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT * FROM Settings WHERE id = 1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){return DB_NOT_FOUND;}
		return mapSQLiteErr(status);
	}

	
	sdbv->mask1 = sqlite3_column_int64(stmt, 1);
	sdbv->maxVideoResolution = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	return DB_OK;
}
int VenceDB::updateSettings(SettingsDBView* sdbv){
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Settings SET mask1 = ?1, maxVideoResolution = ?2 WHERE id = 1");
	if(status != SQLITE_OK){
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, sdbv->mask1);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 2, sdbv->maxVideoResolution);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	return DB_OK;
}
