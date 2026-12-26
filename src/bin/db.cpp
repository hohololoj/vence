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
VenceDB::~VenceDB(){
	sqlite3_close(this->db);
}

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

int VenceDB::init(DBSettings* dbSettings, bool migrate){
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
	
	this->cs = (CRITICAL_SECTION*)malloc(sizeof(CRITICAL_SECTION));
	if(this->cs == NULL){
		return DB_NO_MEM;
	}

	BOOL ok = InitializeCriticalSectionAndSpinCount(this->cs, 4000);
	if(!ok){return DB_GENERAL_FAIL;}
	if(migrate){
		return this->migrate();
	}
	return DB_OK;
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
			"url TEXT DEFAULT NULL,"
			"absolute_path TEXT DEFAULT NULL,"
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
	std::string sql = 
		"CREATE UNIQUE INDEX IF NOT EXISTS idx_videos_unique_url "
		"ON Videos(url)";
	status = sqlite3_exec(
		this->db,
		sql.c_str(),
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
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT id, tag, created_at FROM TAGS WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return this->mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return this->mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NOT_FOUND;
	}

	const unsigned char* nameBuf = NULL;

	tag->id = sqlite3_column_int64(stmt, 0);

	nameBuf = sqlite3_column_text(stmt, 1);
	tag->bName = sqlite3_column_bytes(stmt, 1);
	if(nameBuf == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_UNEXPECTED_NULL_VALUE;
	}

	tag->created_at_sec = sqlite3_column_int64(stmt, 2);
	
	memcpy(tag->name, nameBuf, tag->bName);
	tag->name[tag->bName] = '\0';

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getTagsCount(INT64* cTags){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Tags");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_GENERAL_FAIL;
	}

	*cTags = sqlite3_column_int64(stmt, 0);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::insertTags(TagEntityInsert* tag, INT64* insertedId){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Tags (tag) VALUES(?1) RETURNING id");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag->name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*insertedId = sqlite3_column_int64(stmt, 0);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getTagsListSortAlphabet(int sortValue, std::string& searchStr, std::string& buf){
	EnterCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, searchStr.c_str(), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getTagsListSortDate(int sortValue, std::string& searchStr, std::string& buf){
	EnterCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, searchStr.c_str(), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::updateTagsById(TagEntity* tag){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Tags SET tag = ?1, created_at = unixepoch() WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag->name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 2, tag->id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if(status != SQLITE_DONE){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	if(sqlite3_changes(this->db) == 0){
		LeaveCriticalSection(this->cs);
		return DB_NOT_FOUND;
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::deleteTagById(INT64 id){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Tags WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_step(stmt);

	sqlite3_finalize(stmt);
	
	if(status == SQLITE_DONE){
		LeaveCriticalSection(this->cs);
		return DB_OK;
	}
	else{
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::searchTagsByName(const char* name, TagEntity** te, INT64* cTags){
	EnterCriticalSection(this->cs);
	*cTags = 0;
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Tags WHERE tag LIKE '%' || ?1 || '%'");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	*cTags = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cTags == 0){
		LeaveCriticalSection(this->cs);
		return DB_NOT_FOUND;
	}

	status = prepare(stmt, "SELECT id, tag, created_at FROM Tags WHERE tag LIKE '%' || ?1 || '%'");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	(*te) = (TagEntity*)malloc((*cTags)*sizeof(TagEntity));
	if((*te) == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(tcTags != *cTags){
		*cTags = tcTags;
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::tagExists(const char* tag){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT EXISTS(SELECT 1 FROM Tags WHERE tag = ?1)");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, tag, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_GENERAL_FAIL;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	int exists = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	if(exists == TRUE){
		LeaveCriticalSection(this->cs);
		return DB_OK;
	}
	else{
		LeaveCriticalSection(this->cs);
		return DB_NOT_FOUND;
	}
}

int VenceDB::saveVideoTask(TaskData* td, INT64* updatedAt){

	if(td->url == NULL && td->absolutePath == NULL || td == NULL){
		return DB_BAD_INPUT;
	}

	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO VIDEOS (url, absolute_path, origin_type, state, name, file_extension) VALUES (?1, ?2, ?3, ?4, 'Untitled', '') RETURNING id, updated_at");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(td->url == NULL){
		status = sqlite3_bind_null(stmt, 1);
	}
	else{
		status = sqlite3_bind_text16(stmt, 1, td->url, -1, SQLITE_STATIC);
	}
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	if(td->absolutePath == NULL){
		status = sqlite3_bind_null(stmt, 2);
	}
	else{
		status = sqlite3_bind_text16(stmt, 2, td->absolutePath, -1, SQLITE_STATIC);
	}
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	status = sqlite3_bind_int(stmt, 3, td->originType);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	status = sqlite3_bind_int(stmt, 4, td->state);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		if(status == SQLITE_DONE){
			sqlite3_finalize(stmt);
			LeaveCriticalSection(this->cs);
			return DB_GENERAL_FAIL;
		}
		goto exit_fail;
	}

	td->videoId = sqlite3_column_int64(stmt, 0);
	*updatedAt = sqlite3_column_int64(stmt, 1)*1000;

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;

	exit_fail:{
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::getLoaderSettings(LoaderSettings* ls){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT maxVideoResolution FROM Settings WHERE id = 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	
	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		if(status == SQLITE_DONE){
			return DB_SETTINGS_NOT_FOUND;
		}
		return mapSQLiteErr(status);
	}

	ls->maxVideoHeight = sqlite3_column_int(stmt, 0);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::setVideoPath(INT64 videoId, const WCHAR* path){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET absolute_path = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 1, path, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	status = sqlite3_bind_int64(stmt, 2, videoId);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		goto exit_fail;
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;

	exit_fail:{
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::deleteVideoById(INT64 videoId){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		goto exit_fail;
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;

	exit_fail:{
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::preloadVideo(PreloadVideo* pv){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Videos (name, file_extension, state, origin_type, url, absolute_path) VALUES (?1, ?2, ?3, ?4, ?5, ?6)");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 1, (pv->name != NULL ? pv->name : L"Untitled"), -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_text16(stmt, 2, pv->fileExtension, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 3, pv->state);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 4, pv->origin_type);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 5, pv->url, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 6, pv->absolutePath, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return this->mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::preloadVideosFromURL(PreloadVideoURL* pvu, int pushed, WCHAR* urls){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Videos (name, file_extension, state, origin_type, origin) VALUES (?1, ?2, ?3, ?4, ?5)");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, "Untitled", 8, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 2, "", 0, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 3, VIDEO_DOWNLOAD_PENDING);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 4, ORIGIN_URL);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = begin();
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	
	for(int i = 0; i < pushed; i++){
		int len = pvu[i].originEndIdx - pvu[i].originStartIdx;

		status = sqlite3_bind_text16(stmt, 5, (urls + (pvu[i].originStartIdx)), len*sizeof(WCHAR), SQLITE_STATIC);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
		
		if((status = sqlite3_step(stmt)) != SQLITE_DONE && status != SQLITE_CONSTRAINT_UNIQUE){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
		status = sqlite3_reset(stmt);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
	}

	sqlite3_finalize(stmt);

	status = commit();
	if(status != SQLITE_OK){
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::updateVideoState(INT64 id, INT64 state, int error, INT64 error_code){
	EnterCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 4, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}


	status = sqlite3_step(stmt);
	if(status != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::updateVideoFileInfo(INT64 id, char name[], char extension[], INT64 bFileSize){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET name = ?1, file_extension = ?2, file_size_bytes = ?3 WHERE id = ?4");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 2, extension, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 3, bFileSize);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 4, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::hasPendingTask(bool* hasPendingTask){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT 1 FROM Videos WHERE state = ?1 OR state = ?2 LIMIT 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, VIDEO_DOWNLOAD_PENDING);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	status = sqlite3_bind_int(stmt, 2, VIDEO_PRELOAD_PENDING);
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		if(status == SQLITE_DONE){
			*hasPendingTask = false;
			return DB_OK;
		}
		return mapSQLiteErr(status);
	}

	*hasPendingTask = sqlite3_column_int64(stmt, 0) != 0;
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;

	exit_fail:{
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::setVideoFileInfo(SetVideoFileInfo* svfi){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "UPDATE Videos SET name = ?1, file_extension = ?2 WHERE id = ?3");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text16(stmt, 1, svfi->name, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){goto exit_fail;}

	status = sqlite3_bind_text16(stmt, 2, svfi->fileExtension, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){goto exit_fail;}

	status = sqlite3_bind_int64(stmt, 3, svfi->id);
	if(status != SQLITE_OK){goto exit_fail;}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		goto exit_fail;
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;

	exit_fail:{
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::getUploadingVideos(INT64* cVideos, Video** videosBuf){
	EnterCriticalSection(this->cs);
	Video* vBufPtr = *videosBuf;
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Videos WHERE state <> ?1 AND error <> 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, VIDEO_DONE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_GENERAL_FAIL;
	}

	*cVideos = sqlite3_column_int64(stmt, 0);
	if(*cVideos == 0){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_OK;
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	vBufPtr = (Video*)malloc(sizeof(Video)* (*cVideos));
	*videosBuf = vBufPtr;
	if(vBufPtr == NULL){
		*cVideos = 0;
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}

	status = prepare(stmt, "SELECT id, name, file_extension, file_size_bytes, has_preview, has_meta, duration_ms, state, error, error_type, codec, recode_recommended, is_encrypted, updated_at FROM Videos WHERE state <> ?1 AND error <> 1");
	if(status != SQLITE_OK){
		free(vBufPtr);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, VIDEO_DONE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		free(vBufPtr);
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getErrorVideos(INT64* cVideos, BYTE** gbuf){
	EnterCriticalSection(this->cs);

	*gbuf = NULL;
	*cVideos = 0;

	sqlite3_stmt* stmt = NULL;

	INT64 count;
	BYTE* buf = NULL; // {Video}[int bUrl][int bAbsolutePath][URL][ABSOLUTE PATH]
	INT64 bufIdx = 0;
	INT64 bufCap;

	Video v;

	int status = prepare(stmt, "SELECT COUNT(*) FROM Videos WHERE error = 1");

	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		goto exit_fail;
	}

	count = sqlite3_column_int64(stmt, 0);
	if(count == 0){goto exit;}

	sqlite3_finalize(stmt);
	stmt = NULL;
	status = prepare(stmt, "SELECT id, name, origin_type, url, absolute_path, file_extension, file_size_bytes, has_preview, has_meta, duration_ms, state, error, error_type, codec, recode_recommended, is_encrypted, updated_at FROM Videos WHERE error = 1");
	if(status != SQLITE_OK){
		goto exit_fail;
	}

	bufCap = count*(sizeof(Video)+256+100);
	buf = (BYTE*)malloc(bufCap);
	if(buf == NULL){
		status = SQLITE_NOMEM;
		goto exit_fail;
	}

	while((status = sqlite3_step(stmt)) == SQLITE_ROW){

		v.id = sqlite3_column_int64(stmt, 0);

		const char* name = (const char*)sqlite3_column_text(stmt, 1);
		int bName = sqlite3_column_bytes(stmt, 1);
		memcpy(v.name, name, bName); //not null
		v.name[bName] = '\0';

		v.origin_type = sqlite3_column_int(stmt, 2);

		const char* url = (const char*)sqlite3_column_text(stmt, 3);
		int bUrl = sqlite3_column_bytes(stmt, 3);

		const char* absolutePath = (const char*)sqlite3_column_text(stmt, 4);
		int bAbsolutePath = sqlite3_column_bytes(stmt, 4);

		const char* ext = (const char*)sqlite3_column_text(stmt, 5);
		int bExt = sqlite3_column_bytes(stmt, 5);
		memcpy(v.file_extension, ext, bExt);//not null
		v.file_extension[bExt] = '\0';

		v.file_size_bytes = sqlite3_column_int64(stmt, 6);
		v.has_preview = sqlite3_column_int(stmt, 7);
		v.has_meta = sqlite3_column_int(stmt, 8);
		v.duration_ms = sqlite3_column_int64(stmt, 9);
		v.state = sqlite3_column_int(stmt, 10);
		v.error = sqlite3_column_int(stmt, 11);
		v.error_type = sqlite3_column_int(stmt, 12);
		v.codec = sqlite3_column_int(stmt, 13);
		v.recode_recommended = sqlite3_column_int(stmt, 14);
		v.is_encrypted = sqlite3_column_int(stmt, 15);
		v.updated_at = sqlite3_column_int64(stmt, 16)*1000;

		INT64 need = sizeof(Video) + bUrl + bAbsolutePath + 2 + sizeof(int)*2;
		if(bufCap - need < bufIdx){
			BYTE* newBuf = (BYTE*)realloc(buf, bufCap*2);
			if(newBuf == NULL){
				status = SQLITE_NOMEM;
				goto exit_free;
			}
			buf = newBuf;
			bufCap *= 2;
		}

		memcpy(buf+bufIdx, &v, sizeof(Video));
		
		INT64 strIndex = bufIdx + sizeof(Video) + sizeof(int)*2;

		memcpy(buf+bufIdx+sizeof(Video), (BYTE*)&bUrl, sizeof(int));
		memcpy(buf+strIndex-sizeof(int), (BYTE*)&bAbsolutePath, sizeof(int));

		if(url && bUrl){memcpy(buf+strIndex, url, bUrl);}
		buf[strIndex+bUrl] = '\0';
		strIndex += bUrl + 1;

		if(absolutePath && bAbsolutePath){memcpy(buf+strIndex, absolutePath, bAbsolutePath);}
		buf[strIndex+bAbsolutePath] = '\0';
		bufIdx = strIndex + bAbsolutePath + 1;

		bufIdx = (bufIdx + 7) & ~7;
		if(bufIdx > bufCap){
			BYTE* newBuf = (BYTE*)realloc(buf, bufCap*2);
			if(newBuf == NULL){
				status = SQLITE_NOMEM;
				goto exit_free;
			}
			buf = newBuf;
			bufCap *= 2;
		}
	}

	if(status != SQLITE_DONE){
		goto exit_free;
	}

	exit: {
		sqlite3_finalize(stmt);
		*gbuf = buf;
		*cVideos = count;
		LeaveCriticalSection(this->cs);
		return DB_OK;
	}

	exit_free:{
		free(buf);
	}
	exit_fail:{
		if(stmt){sqlite3_finalize(stmt);}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
}
int VenceDB::hasVideoToDownload(bool* hasVideoToDownload){
	EnterCriticalSection(this->cs);
	*hasVideoToDownload = false;
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT COUNT(*) from Videos WHERE origin_type = ?1 AND state = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, ORIGIN_FILE);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 2, VIDEO_DOWNLOAD_PENDING);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	LeaveCriticalSection(this->cs);
	return sqlite3_column_int64(stmt, 0) != 0;
}
int VenceDB::getVideoToDownload(DownloadVideo* dv){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT id, url FROM Videos WHERE state = ?1 LIMIT 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, VIDEO_DOWNLOAD_PENDING);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	dv->id = sqlite3_column_int64(stmt, 0);

	int originLen;
	const WCHAR* origin = (const WCHAR*)sqlite3_column_text16(stmt, 1);
	originLen = sqlite3_column_bytes16(stmt, 1);

	dv->url = (WCHAR*)malloc(originLen+1);
	if(dv->url == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}
	memcpy(dv->url, origin, originLen);
	dv->url[originLen] = L'\0';
	
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getVideoToLoad(LoadVideo* lv){
	EnterCriticalSection(this->cs);

	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "SELECT id, absolute_path FROM Videos WHERE state = ?1 LIMIT 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, VIDEO_PRELOAD_PENDING);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		if(status == SQLITE_DONE){
			return DB_NOT_FOUND;
		}
		return mapSQLiteErr(status);
	}

	lv->id = sqlite3_column_int64(stmt, 0);
	const WCHAR* absolutePath = (const WCHAR*)sqlite3_column_text16(stmt, 1);
	int bAbsolutePath = sqlite3_column_bytes16(stmt, 1);

	if(bAbsolutePath != 0){
		lv->absolutePath = (WCHAR*)malloc(bAbsolutePath + sizeof(WCHAR));
		if(lv->absolutePath == NULL){
			sqlite3_finalize(stmt);
			LeaveCriticalSection(this->cs);
			return DB_NO_MEM;
		}
		memcpy(lv->absolutePath, absolutePath, bAbsolutePath);
		lv->absolutePath[bAbsolutePath/sizeof(WCHAR)] = L'\0';
	}
	else{
		lv->absolutePath = NULL;
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::updateVideoSize(INT64 id, INT64 bSize){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET file_size_bytes = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, bSize);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return mapSQLiteErr(status);
}
int VenceDB::getVideoStreamInfo(INT64 id, StreamVideoInfo** svi){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT file_size_bytes, file_extension, is_encrypted FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*svi = (StreamVideoInfo*)malloc(sizeof(StreamVideoInfo));
	if(*svi == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}

	(*svi)->file_size_bytes = sqlite3_column_int64(stmt, 0);

	const char* ext = (const char*)sqlite3_column_text(stmt, 1);
	int bExt = sqlite3_column_bytes(stmt, 1);
	memcpy((*svi)->fileExtension, ext, min(16*sizeof(char), (UINT64)bExt));
	(*svi)->fileExtension[min(16ull, bExt/sizeof(char))] = L'\0';

	(*svi)->is_encrypted = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::setVideoDuration(INT64 id, INT64 duration){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "UPDATE Videos SET duration_ms = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, duration);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::setHasPreview(INT64 id, bool has_preview){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Videos SET has_preview = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 1, (has_preview ? 1 : 0));
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if(sqlite3_step(stmt) != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	sqlite3_finalize(stmt);
	
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getVideoUploadStateInfo(INT64 id, UploadStateInfo** usi){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "SELECT has_preview, has_meta, is_encrypted FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	(*usi) = (UploadStateInfo*)malloc(sizeof(UploadStateInfo));
	if(*usi == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}

	(*usi)->has_preview = sqlite3_column_int(stmt, 0);
	(*usi)->has_meta = sqlite3_column_int(stmt, 1);
	(*usi)->is_encrypted = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getVideoById(INT64 id, Video** v){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;
	
	int status = prepare(stmt, "SELECT id, name, origin_type, url, file_extension, file_size_bytes, has_preview, has_meta, duration_ms, state, error, error_type, codec, recode_recommended, is_encrypted, updated_at, absolute_path FROM Videos WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	(*v) = (Video*)malloc(sizeof(Video));
	if((*v) == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}

	(*v)->id = sqlite3_column_int64(stmt, 0);

	const char* name = (const char*)sqlite3_column_text(stmt, 1);
	int bName = sqlite3_column_bytes(stmt, 1);
	memcpy((*v)->name, name, bName);
	(*v)->name[bName] = '\0';

	(*v)->origin_type = sqlite3_column_int(stmt, 2);

	const char* url = (const char*)sqlite3_column_text(stmt, 3);
	int bUrl = sqlite3_column_bytes(stmt, 3);
	(*v)->url = (char*)malloc(bUrl+1);
	if((*v)->url == NULL){
		sqlite3_finalize(stmt);
		free(*v);
		(*v) = NULL;
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}
	if(url != NULL){
		memcpy((*v)->url, url, bUrl);
	}
	(*v)->url[bUrl] = '\0';
	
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

	const char* path = (const char*)sqlite3_column_text(stmt, 16);
	int bPath = sqlite3_column_bytes(stmt, 16);
	(*v)->absolute_path = (char*)malloc(bPath+1);
	if((*v)->absolute_path == NULL){
		sqlite3_finalize(stmt);
		free(*v);
		free((*v)->url);
		(*v) = NULL;
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}
	if(path != NULL){
		memcpy((*v)->absolute_path, path, bPath);
	}
	(*v)->absolute_path[bPath] = '\0';

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::setVideoMeta(SetVideoMeta* svm){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM TagVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = begin();
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "INSERT INTO TagVideos VALUES(?1, ?2)");;
	if(status != SQLITE_OK){
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		rollback();
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}


	UINT cTags = svm->cTags;
	for(UINT i = 0; i < cTags; i++){
		status = sqlite3_bind_int64(stmt, 2, svm->tagIds[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}

		if((status = sqlite3_step(stmt)) != SQLITE_DONE){
			int rc = mapSQLiteErr(status);
			sqlite3_finalize(stmt);
			rollback();
			if(rc == DB_NO_FOREIGN_KEY){
				LeaveCriticalSection(this->cs);
				return DB_TAG_NOT_EXISTS;
			}
			LeaveCriticalSection(this->cs);
			return rc;
		}

		status = sqlite3_reset(stmt);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "INSERT INTO NoteVideos VALUES (?1, ?2)");
	if(status != SQLITE_OK){
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	UINT cNotes = svm->cNotes;
	for(UINT i = 0; i < cNotes; i++){
		status = sqlite3_bind_int64(stmt, 2, svm->noteIds[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}

		if((status = sqlite3_step(stmt)) != SQLITE_DONE){
			int rc = mapSQLiteErr(status);
			sqlite3_finalize(stmt);
			rollback();
			if(rc == DB_NO_FOREIGN_KEY){
				LeaveCriticalSection(this->cs);
				return DB_NOTE_NOT_EXISTS;
			}
			LeaveCriticalSection(this->cs);
			return rc;
		}

		status = sqlite3_reset(stmt);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			rollback();
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
	}

	sqlite3_finalize(stmt);
	stmt = NULL;

	status = prepare(stmt, "UPDATE Videos SET name = ?1, has_meta = 1 WHERE id = ?2");
	if(status != SQLITE_OK){
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, svm->name, svm->bName, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, svm->videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);

	status = commit();
	if(status != SQLITE_OK){
		rollback();
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getVideoNotes(INT64 videoId, BYTE** buf, INT64* cNotes, size_t* minLength){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;
	*buf = NULL;
	BYTE* lBuf = NULL;
	*minLength = 0;

	int status = prepare(stmt, "SELECT COUNT(*) FROM NoteVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_GENERAL_FAIL;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*cNotes = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cNotes == 0){
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	size_t offset = 0;
	size_t bufLen = sizeof(Note)*10;
	size_t need = 0;

	lBuf = (BYTE*)malloc(bufLen);
	if(lBuf == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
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
				LeaveCriticalSection(this->cs);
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
				LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*buf = lBuf;
	*minLength = bufLen;
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getVideoTags(INT64 videoId, BYTE** buf, INT64* cTags, size_t* minLength){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;
	*buf = NULL;
	*minLength = 0;

	int status = prepare(stmt, "SELECT COUNT(*) FROM TagVideos WHERE video_id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_GENERAL_FAIL;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*cTags = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	stmt = NULL;

	if(*cTags == 0){
		LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	
	status = sqlite3_bind_int64(stmt, 1, videoId);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	size_t bufLen = sizeof(StaticTag)*10;
	BYTE* lBuf = (BYTE*)malloc(bufLen);
	if(lBuf == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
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
				LeaveCriticalSection(this->cs);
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
				LeaveCriticalSection(this->cs);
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
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*minLength = bufLen;
	*buf = lBuf;
	LeaveCriticalSection(this->cs);
	return DB_OK;
}

int VenceDB::insertNote(const char* text, INT64* returnId){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "INSERT INTO Notes (text) VALUES(?1) RETURNING id");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, text, -1, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_GENERAL_FAIL;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*returnId = sqlite3_column_int64(stmt, 0);
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getNoteByID(INT64 id, Note* n){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT id, text, created_at FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	n->id = id;
	
	const char* text = (const char*)sqlite3_column_text(stmt, 1);
	n->bText = min(MAX_NOTE_LENGTH, sqlite3_column_bytes(stmt, 1));

	if(text == NULL){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return DB_NO_MEM;
	}

	if(n->bText != 0){
		memcpy(n->text, text, n->bText);
	}
	n->text[n->bText] = '\0';

	n->created_at = sqlite3_column_int64(stmt, 2)*1000;

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::deleteNote(INT64 id){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	
	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::batchDeleteNote(INT64* ids, INT64 cNotes){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "DELETE FROM Notes WHERE id = ?1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_exec(this->db, "BEGIN", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	for(INT64 i = 0; i < cNotes; i++){
		status = sqlite3_bind_int64(stmt, 1, ids[i]);
		if(status != SQLITE_OK){
			sqlite3_finalize(stmt);
			sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
		status = sqlite3_step(stmt);
		if(status != SQLITE_DONE){
			sqlite3_finalize(stmt);
			sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
			LeaveCriticalSection(this->cs);
			return mapSQLiteErr(status);
		}
		sqlite3_reset(stmt);
	}

	sqlite3_finalize(stmt);

	status = sqlite3_exec(this->db, "COMMIT", NULL, NULL, NULL);
	if(status != SQLITE_OK){
		sqlite3_exec(this->db, "ROLLBACK", NULL, NULL, NULL);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::editNote(INT64 id, const char* text, UINT bText){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Notes SET text = ?1 WHERE id = ?2");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_text(stmt, 1, text, bText, SQLITE_STATIC);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 2, id);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	const int cChanged = sqlite3_changes(this->db);
	sqlite3_finalize(stmt);
	
	if(cChanged == 0){
		LeaveCriticalSection(this->cs);
		return DB_NOT_FOUND;
	}

	LeaveCriticalSection(this->cs);
	return DB_OK;
}

int VenceDB::getSettings(SettingsDBView* sdbv){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT * FROM Settings WHERE id = 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sdbv->mask1 = sqlite3_column_int64(stmt, 1);
	sdbv->maxVideoResolution = sqlite3_column_int(stmt, 2);

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::updateSettings(SettingsDBView* sdbv){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "UPDATE Settings SET mask1 = ?1, maxVideoResolution = ?2 WHERE id = 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int64(stmt, 1, sdbv->mask1);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	status = sqlite3_bind_int(stmt, 2, sdbv->maxVideoResolution);
	if(status != SQLITE_OK){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_DONE){
		sqlite3_finalize(stmt);
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
int VenceDB::getMaxVideoResolution(int* maxVideoResolution){
	EnterCriticalSection(this->cs);
	sqlite3_stmt* stmt = NULL;

	int status = prepare(stmt, "SELECT maxVideoResolution FROM Settings WHERE id = 1");
	if(status != SQLITE_OK){
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	if((status = sqlite3_step(stmt)) != SQLITE_ROW){
		sqlite3_finalize(stmt);
		if(status == SQLITE_DONE){
			LeaveCriticalSection(this->cs);
			return DB_NOT_FOUND;			
		}
		LeaveCriticalSection(this->cs);
		return mapSQLiteErr(status);
	}

	*maxVideoResolution = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);
	LeaveCriticalSection(this->cs);
	return DB_OK;
}
