#include "win_prelude.h"
#include "server.hpp"
#include "httplib.h"
#include <thread>
#include "db.hpp"
#include "api.hpp"
#include "returnCodes.hpp"
#include "vence.version.hpp"
#include "settings.hpp"

#pragma warning(push)
#pragma warning(disable: 4996)
#pragma warning(disable: 5054)
#include <rapidjson/document.h>
#include <rapidjson/error/en.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#pragma warning(pop)

#define SORT_DATE 1
#define SORT_ALPHABET 2

#define TO_BYTES(mb) ((mb) << 20)

int parseRange(std::string rangeHeader, RangeHeader* rh){
	if(rh == NULL){return RANGE_INVALID_ALLOC;}

	size_t len = rangeHeader.length();
	if(len == 0){
		rh->bFromIdx = RANGE_NOT_FILLED;
		rh->bToIdx = RANGE_NOT_FILLED;
	}
	
	UINT64 bytesStartIdx = RANGE_NOT_FILLED;
	UINT64 bytesEndIdx = RANGE_NOT_FILLED;
	BOOL isMultiRanged = FALSE;

	const char* strHeader = rangeHeader.c_str();
	char* workStr = (char*)_alloca(23*sizeof(char));

	int index = 0;
	int strIndex = 0;
	while(index < len && strIndex < 23 && strHeader[index] != '='){
		if(strHeader[index] != ' '){
			workStr[strIndex] = strHeader[index];
			strIndex++;
		}
		index++;
	}
	if(index < len-1){index++;}
	workStr[strIndex] = '\0';
	
	if(strIndex != 5){ //b y t e s \0
		return RANGE_INVALID;
	}
	if(strcmp(workStr, "bytes\0") != 0){
		return RANGE_INVALID;
	}

	strIndex = 0;
	while(index < len && strIndex < 23 && strHeader[index] != '-'){
		if(strHeader[index] != ' '){
			workStr[strIndex] = strHeader[index];
			strIndex++;
		}
		index++;
	}
	if(index >= len || strHeader[index] != '-'){
		return RANGE_INVALID;
	}
	workStr[strIndex] = '\0';

	char* end = NULL;

	if(strIndex != 0){
		bytesStartIdx = strtoull(workStr, &end, 10);
		if(end == workStr){return RANGE_INVALID;}
	}

	strIndex = 0;
	end = NULL;
	while(index < len && strIndex < 23 && strHeader[index] >= '0' && strHeader[index] <= '9'){
		workStr[strIndex] = strHeader[index];
		index++;
		strIndex++;
	}
	workStr[strIndex] = '\0';
	
	if(strIndex != 0){
		bytesEndIdx = strtoull(workStr, &end, 10);
		if(end == workStr){return RANGE_INVALID;}
	}

	while(index<len){
		if(strHeader[index] >= '0' && strHeader[index] <= '9'){
			isMultiRanged = TRUE;
			break;
		}
		index++;
	}

	rh->bFromIdx = bytesStartIdx;
	rh->bToIdx = bytesEndIdx;
	rh->isMultiPart = isMultiRanged;
	return RANGE_PARSED;
}
void setResFailCode(httplib::Response& res, int statusCode, ReturnCodes code){
	res.status = statusCode;
	std::string response = "{\"status\": false, \"errCode\": " + std::to_string(code) + "}";
	res.set_content(response, "application/json");
}
ReturnCodes escJson(std::string& str){
	size_t len = str.length();
	
	char* buf = (char*)malloc(len*2+1);
	if(buf == NULL){
		return VENCE_NO_MEMORY;
	}
	int bufIdx = 0;
	const char* cstr = str.c_str();
	for(size_t i = 0; i < len; i++){
		switch(cstr[i]){
			case '"': {buf[bufIdx++] = '\\'; buf[bufIdx++] = '"'; break;}
			case '\\': {buf[bufIdx++] = '\\'; buf[bufIdx++] = '\\'; break;}
			case '\n': { buf[bufIdx++] = '\\'; buf[bufIdx++] = 'n'; break; }
			case '\r': { buf[bufIdx++] = '\\'; buf[bufIdx++] = 'r'; break; }
			case '\t': { buf[bufIdx++] = '\\'; buf[bufIdx++] = 't'; break; } 
			case '\b': { buf[bufIdx++] = '\\'; buf[bufIdx++] = 'b'; break; } 
			case '\f': { buf[bufIdx++] = '\\'; buf[bufIdx++] = 'f'; break; }
			default: {buf[bufIdx++] = cstr[i];}
		}
	}

	str.clear();
	str.append(buf, bufIdx);
	free(buf);
	return VENCE_OK;
}
ReturnCodes cEscJson(char* str, char** dest, int* bStr){ //dest должен быть выделен
	
	int bufIdx = 0;
	int len = *bStr;
	for(int i = 0; i < len; i++){
		switch(str[i]){
			case '"': {(*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = '"'; break;}
			case '\\': {(*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = '\\'; break;}
			case '\n': { (*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = 'n'; break; }
			case '\r': { (*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = 'r'; break; }
			case '\t': { (*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = 't'; break; } 
			case '\b': { (*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = 'b'; break; } 
			case '\f': { (*dest)[bufIdx++] = '\\'; (*dest)[bufIdx++] = 'f'; break; }
			default: {(*dest)[bufIdx++] = str[i];}
		}
	}

	*bStr = bufIdx;
	return VENCE_OK;
}

VenceServer::VenceServer(ServerSettings* serverSettings, VenceDB* db, VenceAPI* api, SettingsController* settingsController){
	this->workpath = serverSettings->workpath;
	this->db = db;
	this->api = api;
	this->settingsController = settingsController;
}
VenceServer::~VenceServer(){}

void VenceServer::getTagsList(const httplib::Request& req, httplib::Response& res){
	std::string sortType = "";
	std::string sortValue = "";
	std::string searchStr = "";

	if(!req.has_param("sortType")){
		res.status = 400;
		res.set_content(R"({"error":"bad request: no sort type present"})", "application/json");
		return;
	}
	if(!req.has_param("sortValue")){
		res.status = 400;
		res.set_content(R"({"error":"bad request: no sort value present"})", "application/json");
		return;
	}
	sortType = req.get_param_value("sortType");
	sortValue = req.get_param_value("sortValue");
	if(req.has_param("searchStr")){
		searchStr = req.get_param_value("searchStr");
	}

	if(sortType.empty() || sortValue.empty()){
		res.status = 400;
		res.set_content(R"({"error":"bad request"})", "application/json");
		return;
	}

	int iSortType = 0;
	int iSortValue = 0;
	try {
		iSortType = std::stoi(sortType);
		iSortValue = std::stoi(sortValue);
	} catch (const std::exception &) {
		res.status = 400;
		res.set_content(R"({"error":"invalid_params"})", "application/json");
		return;
	}

	if(iSortValue != SORT_ASC && iSortValue != SORT_DESC){
		res.status = 400;
		res.set_content(R"({"error":"bad request"})", "application/json");
		return;
	}

	std::string buf;
	int status = DB_GENERAL_FAIL;

	switch(iSortType){
		case SORT_ALPHABET: {
			status = this->db->getTagsListSortAlphabet(iSortValue, searchStr, buf);
			if(status != DB_OK){
				res.status = 500;
				std::string response = "{\"error\": " + std::to_string(mapDBCodes(status)) + "}";
				res.set_content(response, "application/json");
				return;
			}
			break;
		}
		case SORT_DATE: {
			status = this->db->getTagsListSortDate(iSortValue, searchStr, buf);
			if(status != DB_OK){
				res.status = 500;
				std::string response = "{\"error\": " + std::to_string(mapDBCodes(status)) + "}";
				res.set_content(response, "application/json");
				return;
			}
			break;
		}
		default: {
			res.status = 400;
			res.set_content(R"({"error":"bad request"})", "application/json");
			return;
		}
	}
	
	res.status = 200;
	res.set_content(buf, "application/json");
	return;
}
void VenceServer::getTagsCount(const httplib::Request& req, httplib::Response& res){
	INT64 cTags = 0;
	int status = this->db->getTagsCount(&cTags);
	if(status != DB_OK){
		status = mapDBCodes(status);
		res.status = 500;
		std::string response = "{\"error\": " + std::to_string(status) + "}";
		res.set_content(response, "application/json");
		return;
	}
	std::string response = "{\"count\": " + std::to_string(cTags) + "}";
	res.status = 200;
	res.set_content(response, "application/json");
	return;
}
void VenceServer::getTagsById(const httplib::Request& req, httplib::Response& res){
	std::string idstr = "";
	idstr = req.path_params.at("id");
	if(idstr.empty()){
		res.status = 400;
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_BAD_INPUT) + "}";
		res.set_content(response, "application/json");
		return;
	}
	INT64 id = 0;
	try{
		id = std::stoll(idstr);
	}
	catch(const std::exception&){
		res.status = 400;
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_BAD_INPUT) + "}";
		res.set_content(response, "application/json");
		return;
	}

	TagEntity tag;

	int status = this->db->getTagsById(id, &tag);
	if(status != DB_OK){
		res.status = 500;
		std::string response = "{\"error\": " + std::to_string(mapDBCodes(status)) + "}";
		res.set_content(response, "application/json");
		return;
	}

	std::string outBuf = "{\"status\": true, \"tag\": {\"id\":" + std::to_string(tag.id) + ",\"tag\":\"" + tag.name + "\",\"created_at\":" + std::to_string(tag.created_at_sec*1000) + "}}";

	res.status = 200;
	res.set_content(outBuf, "application/json");
	return;
}
void VenceServer::insertTags(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	TagEntityInsert tag;

	if(d.HasParseError()){
		res.status = 400;
		std::string response = "\"status\": false, errCode: " + std::to_string(VENCE_BAD_INPUT) + "}";
        res.set_content(response, "application/json");
        return;
	}
	if (!d.IsObject()) {
        res.status = 400;
        std::string response = "\"status\": false, errCode: " + std::to_string(VENCE_BAD_INPUT) + "}";
        res.set_content(response, "application/json");
        return;
    }

	if(!d.HasMember("tag")){
		res.status = 400;
    	std::string response = "\"status\": false, errCode: " + std::to_string(VENCE_BAD_INPUT) + "}";
        res.set_content(response, "application/json");
    	return;
	}
	if(!d["tag"].IsString()){
		res.status = 400;
    	std::string response = "\"status\": false, errCode: " + std::to_string(VENCE_BAD_INPUT) + "}";
        res.set_content(response, "application/json");
    	return;
	}

	const char* tagName = d["tag"].GetString();
	int tagNameLen = d["tag"].GetStringLength();
	if(tagNameLen > 256 || tagNameLen < 1){
		res.status = 400;
    	std::string response = "\"status\": false, errCode: " + std::to_string(VENCE_BAD_INPUT) + "}";
        res.set_content(response, "application/json");
    	return;
	}

	memcpy(tag.name, tagName, tagNameLen);
	tag.name[tagNameLen] = '\0';

	INT64 retId = 0;
	int status = this->db->insertTags(&tag, &retId);

	if(status != DB_OK){
		res.status = 500;
		std::string response = "\"status\": false, errCode: " + std::to_string(mapDBCodes(status)) + "}";
        res.set_content(response, "application/json");
		return;
	}

	res.status = 200;
	std::string retString = "{\"status\": true, \"returnId\":" + std::to_string(retId) + "}";
    res.set_content(retString, "application/json");
    return;
}
void VenceServer::updateTags(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	TagEntity tag;

	if (d.HasParseError()) {
        res.status = 400;
        res.set_content(R"({"error":"invalid json"})", "application/json");
        return;
    }
	if (!d.IsObject()) {
        res.status = 400;
        res.set_content(R"({"error":"expected object"})", "application/json");
        return;
    }
	
	if(!d.HasMember("id")){
		res.status = 400;
    	res.set_content(R"({"error":"id expected"})", "application/json");
    	return;
	}
	if(!d.HasMember("tag")){
		res.status = 400;
    	res.set_content(R"({"error":"tag name expected"})", "application/json");
    	return;
	}

	if(!d["id"].IsInt64()){
		res.status = 400;
    	res.set_content(R"({"error":"expected id to be integer"})", "application/json");
    	return;
	}
	if(!d["tag"].IsString()){
		res.status = 400;
    	res.set_content(R"({"error":"expected tag to be string"})", "application/json");
    	return;
	}
	int bName = d["tag"].GetStringLength();
	if(bName < 1 || bName > 256){
		res.status = 400;
    	res.set_content(R"({"error":"tag name length must be 1-256"})", "application/json");
    	return;
	}

	tag.id = d["id"].GetInt64();
	const char* nameTmp = d["tag"].GetString();
	memcpy(tag.name, nameTmp, bName);
	tag.name[bName] = '\0';

	int status = this->db->updateTagsById(&tag);
	if(status != DB_OK){
		res.status = 500;
		std::string response = "{\"error\": " + std::to_string(mapDBCodes(status)) + "}";
		res.set_content(response, "application/json");
		return;
	}

	res.status = 200;
    res.set_content(R"({"ok": true})", "application/json");
    return;
}
void VenceServer::deleteTags(const httplib::Request& req, httplib::Response& res){
	std::string idstr = "";
	idstr = req.path_params.at("id");
	if(idstr.empty()){
		res.status = 400;
		res.set_content(R"({"error":"bad request"})", "application/json");
		return;
	}

	INT64 id = std::stoll(idstr);
	int status = this->db->deleteTagById(id);

	if(status != DB_OK){
		res.status = 500;
		std::string response = "{\"error\": " + std::to_string(mapDBCodes(status)) + "}";
		res.set_content(response, "application/json");
		return;
	}

	res.status = 200;
	res.set_content(R"({"ok": true})", "application/json");
	return;
}
void VenceServer::searchTags(const httplib::Request& req, httplib::Response& res){

	if(!req.has_param("input")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	std::string input = req.get_param_value("input");
	if(input.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 cTags = 0;
	TagEntity* te = NULL;
	
	int dbStatus = this->db->searchTagsByName(input.c_str(), &te, &cTags);
	if(dbStatus != DB_OK && dbStatus != DB_NOT_FOUND){
		if(te != NULL){
			free(te);
		}
		setResFailCode(res, 200, mapDBCodes(dbStatus));
		return;
	}

	if(dbStatus == DB_NOT_FOUND || cTags == 0){
		if(te != NULL){
			free(te);
		}
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_NOT_FOUND) + "}";
		res.status = 200;
		res.set_content(response, "application/json");
		return;
	}

	std::string jsonStr;
	jsonStr.reserve(1024);

	char* escName = (char*)malloc(MAX_TAG_NAME_CHARS*2+1);
	if(escName == NULL){
		if(te != NULL){free(te);}
		setResFailCode(res, 200, VENCE_NO_MEMORY);
		return;
	}

	jsonStr = "{\"status\": true, \"tags\": {";
	for(INT64 i = 0; i < cTags; i++){
		if(i != 0){jsonStr += ",";}

		jsonStr += "\"" + std::to_string(te[i].id) + "\": {";

		jsonStr += "\"tag\": \"";
		char* name = te[i].name;
		int bName = te[i].bName;
		ReturnCodes status = cEscJson(name, &escName, &bName);
		if(status != VENCE_OK){
			if(te != NULL){free(te);}
			if(escName != NULL){free(escName);}
			setResFailCode(res, 200, status);
			return;
		}
		jsonStr.append(escName, bName);
	
		jsonStr += "\", \"created_at\": " + std::to_string(te[i].created_at_sec*1000);

		jsonStr += "}";
	}

	jsonStr += "}}";

	free(te);
	free(escName);
	res.status = 200;
	res.set_content(jsonStr, "application/json");
	return;
}
void VenceServer::tagExists(const httplib::Request& req, httplib::Response& res){
	if(!req.has_param("input")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	std::string input = req.get_param_value("input");
	if(input.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	int status = this->db->tagExists(input.c_str());

	if(status == DB_OK){
		res.status = 200;
		res.set_content("{\"status\": true, \"exists\": true}", "application/json");
		return;
	}
	else if(status == DB_NOT_FOUND){
		res.status = 200;
		res.set_content("{\"status\": true, \"exists\": false}", "application/json");
		return;
	}
	else{
		setResFailCode(res, 500, mapDBCodes(status));
		return;
	}
}

std::string VenceServer::getMimeType(const std::string& ext){
	std::string lowerExt = ext;
	for (char& c : lowerExt) {
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	}

	if (lowerExt == "mp4" || lowerExt == "m4v")  return "video/mp4";
	if (lowerExt == "webm")                      return "video/webm";
	if (lowerExt == "mkv")                       return "video/x-matroska";
	if (lowerExt == "mov")                       return "video/quicktime";
	if (lowerExt == "avi")                       return "video/x-msvideo";
	if (lowerExt == "wmv")                       return "video/x-ms-wmv";
	if (lowerExt == "flv")                       return "video/x-flv";
	if (lowerExt == "ts" || lowerExt == "m2ts")  return "video/mp2t";
	if (lowerExt == "3gp")                       return "video/3gpp";
	if (lowerExt == "ogv" || lowerExt == "ogg")  return "video/ogg";

	return "application/octet-stream";
}

void VenceServer::getUploadingVideos(const httplib::Request& req, httplib::Response& res){
	Video* videos = NULL;
	INT64 cVideos = 0;
	int status = this->db->getUploadingVideos(&cVideos, &videos);

	if(status != DB_OK){
		res.status = 500;
		std::string message = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_DB_GENERAL_ERROR) + "}";
		res.set_content(message, "application/json");
		return;
	}

	if(cVideos == 0){
		res.status = 204;
		return;
	}

	std::string jsonStr;
	jsonStr.reserve(cVideos*sizeof(Video));
	jsonStr = "{";
	for(INT64 i = 0; i < cVideos; i++){
		jsonStr += "\"";
		jsonStr += std::to_string(videos[i].id);
		jsonStr += "\": {\"name\":\"";
		jsonStr += videos[i].name;
		jsonStr += "\", \"file_extension\":\"";
		jsonStr += videos[i].file_extension;
		jsonStr += "\", \"file_size_bytes\":";
		jsonStr += std::to_string(videos[i].file_size_bytes);
		jsonStr += ", \"has_preview\":";
		jsonStr += videos[i].has_preview ? "true" : "false";
		jsonStr += ", \"has_meta\":";
		jsonStr += videos[i].has_meta ? "true" : "false";
		jsonStr += ", \"duration_ms\":";
		jsonStr += std::to_string(videos[i].duration_ms);
		jsonStr += ", \"state\":";
		jsonStr += std::to_string(videos[i].state);
		jsonStr += ", \"error\":";
		jsonStr += videos[i].error ? "true" : "false";
		jsonStr += ", \"error_type\":";
		jsonStr += std::to_string(videos[i].error_type);
		jsonStr += ", \"codec\":";
		jsonStr += std::to_string(videos[i].codec);
		jsonStr += ", \"recode_recommended\":";
		jsonStr += videos[i].recode_recommended ? "true" : "false";
		jsonStr += ", \"is_encrypted\":";
		jsonStr += videos[i].is_encrypted ? "true" : "false";
		jsonStr += ", \"updated_at\":";
		jsonStr += std::to_string(videos[i].updated_at);
		
		jsonStr += (i+1 == cVideos) ? "}" : "},";
	}
	jsonStr += "}";

	res.status = 200;
	res.set_content(jsonStr, "application/json");
}
void VenceServer::getErrorVideos(const httplib::Request& req, httplib::Response& res){
	BYTE* buf = NULL;
	INT64 cVideos = 0;
	int status = this->db->getErrorVideos(&cVideos, &buf);
	if(status != DB_OK){
		setResFailCode(res, 500, mapDBCodes(status));
		return;
	}
	if(cVideos == 0){
		res.status = 200;
		res.set_content("{\"status\": true, \"videos\": {}}", "application/json");
		if(buf){free(buf);}
		return;
	}

	Video* v;
	INT64 idx = 0;

	std::string jsonStr;
	jsonStr.reserve(1024);
	jsonStr += "{\"status\": true, \"videos\": {";

	std::string bufStr;

	for(INT64 i = 0; i < cVideos; i++){
		if(i > 0){jsonStr += ",";}
		v = (Video*)(buf + idx);
		idx += sizeof(Video);

		int bUrl = *((int*)(buf+idx));
		int bAbsolutePath = *((int*)(buf+idx+sizeof(int)));
		idx += 2*sizeof(int);

		const char* url = (const char*)buf + idx;
		const char* absolutePath = (const char*)buf + idx + 1 + bUrl;

		idx += (bUrl + bAbsolutePath + 2);
		idx = (idx + 7) & ~7;

		jsonStr += "\"";
		jsonStr += std::to_string(v->id);

		bufStr.clear();
		bufStr += v->name;
		ReturnCodes rc = escJson(bufStr);
		if(rc != VENCE_OK){
			free(buf);
			setResFailCode(res, 500, rc);
			return;
		}

		jsonStr += "\": {\"name\": \"";
		jsonStr += bufStr;

		jsonStr += "\",\"origin_type\": ";
		jsonStr += std::to_string(v->origin_type);

		bufStr.clear();
		bufStr.assign(url, bUrl);
		rc = escJson(bufStr);
		if(rc != VENCE_OK){
			free(buf);
			setResFailCode(res, 500, rc);
			return;
		}

		jsonStr += ", \"url\": \"";
		jsonStr += bufStr;

		bufStr.clear();
		bufStr.assign(absolutePath, bAbsolutePath);
		rc = escJson(bufStr);
		if(rc != VENCE_OK){
			free(buf);
			setResFailCode(res, 500, rc);
			return;
		}

		jsonStr += "\", \"absolute_path\": \"";
		jsonStr += bufStr;
		
		jsonStr += "\", \"file_extension\": \"";
		jsonStr += v->file_extension;

		jsonStr += "\", \"file_size_bytes\": ";
		jsonStr += std::to_string(v->file_size_bytes);

		jsonStr += ", \"has_preview\": ";
		jsonStr += v->has_preview == TRUE ? "true" : "false";

		jsonStr += ", \"has_meta\": ";
		jsonStr += v->has_meta == TRUE ? "true" : "false";

		jsonStr += ", \"duration_ms\": ";
		jsonStr += std::to_string(v->duration_ms);

		jsonStr += ", \"state\": ";
		jsonStr += std::to_string(v->state);

		jsonStr += ", \"error\": ";
		jsonStr += v->error == TRUE ? "true" : "false";

		jsonStr += ", \"error_type\": ";
		jsonStr += std::to_string(v->error_type);

		jsonStr += ", \"codec\": ";
		jsonStr += std::to_string(v->codec);
		
		jsonStr += ", \"recode_recommended\": ";
		jsonStr += v->recode_recommended == TRUE ? "true" : "false";

		jsonStr += ", \"is_encrypted\": ";
		jsonStr += v->is_encrypted == TRUE ? "true" : "false";

		jsonStr += ", \"updated_at\": ";
		jsonStr += std::to_string(v->updated_at);

		jsonStr += "}";
	}
	jsonStr += "}}";

	res.status = 200;
	res.set_content(jsonStr, "application/json");
	free(buf);
	return;
}
void VenceServer::getVideoStream(const httplib::Request& req, httplib::Response& res){
	const_cast<httplib::Request&>(req).ranges.clear();
	if(cwd == NULL){
		res.status = 500;
		std::string message = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_NO_CWD) + "}";
		res.set_content(message, "application/json");
		return;
	}

	std::string id = req.path_params.at("id");
	INT64 iid = -1;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception &){
		res.status = 400;
		std::string message = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_BAD_INPUT) + "}";
		res.set_content(message, "application/json");
		return;
	}
	if(iid < 1){
		res.status = 400;
		std::string message = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_BAD_INPUT) + "}";
		res.set_content(message, "application/json");
		return;
	}

	std::wstring absoluteVideoPath = cwd;
	absoluteVideoPath += L"videos/" + std::to_wstring(iid) + L".vence";

	StreamVideoInfo* svi = NULL;
	int status = this->db->getVideoStreamInfo(iid, &svi);
	if(status != DB_OK){
		if(svi){free(svi);}
		res.status = 500;
		std::string response = "{\"status\": false, errCode: " + std::to_string(mapDBCodes(status)) + "}";
		return;
	}
	if(svi->file_size_bytes == 0){
		free(svi);
    	res.status = 200;
		res.set_header("Content-Length", "0");
    	return;
	}

	std::string rangeHeader = req.get_header_value("Range");
	UINT64 bStartIdx = 0;
	UINT64 bEndIdx = 0;

	BYTE* buf;
	UINT64 bufSize = TO_BYTES(4);
	buf = (BYTE*)malloc(bufSize);
	if(buf == NULL){
		bufSize = TO_BYTES(2);
		buf = (BYTE*)malloc(bufSize);
		if(buf == NULL){
			bufSize = TO_BYTES(1);
			buf = (BYTE*)malloc(bufSize);
			if(buf == NULL){
				free(svi);
				res.status = 400;
				std::string message = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_NO_MEMORY) + "}";
				res.set_content(message, "application/json");
				return;
			}
		}
	}

	int retStatusCode = 200;
	if(rangeHeader.empty()){
		bEndIdx = min((UINT64)svi->file_size_bytes-1, bufSize-1);
	}
	else{
		RangeHeader rh;
		status = parseRange(rangeHeader, &rh);
		if(status != RANGE_PARSED){
			free(svi);
			free(buf);
			if(status == RANGE_INVALID){
				retStatusCode = 400;
			}
			else{
				retStatusCode = 500;
			}
			res.status = retStatusCode;
			return;
		}
		if(rh.bFromIdx == RANGE_NOT_FILLED && rh.bToIdx == RANGE_NOT_FILLED){
			bStartIdx = 0;
			bEndIdx = svi->file_size_bytes-1;
		}
		else if(rh.bFromIdx == RANGE_NOT_FILLED && rh.bToIdx != RANGE_NOT_FILLED){
			if(rh.bToIdx >= svi->file_size_bytes){
				bStartIdx = 0;
			}
			else{
				bStartIdx = svi->file_size_bytes-rh.bToIdx;
			}
			bEndIdx = svi->file_size_bytes-1;	
		}
		else if(rh.bFromIdx != RANGE_NOT_FILLED && rh.bToIdx == RANGE_NOT_FILLED){
			bStartIdx = rh.bFromIdx;
			bEndIdx = svi->file_size_bytes-1;
		}
		else{
			bStartIdx = rh.bFromIdx;
			bEndIdx = rh.bToIdx;
		}
	}

	UINT64 bTotal = bEndIdx - bStartIdx + 1;
	if(bStartIdx >= svi->file_size_bytes || bStartIdx > bEndIdx){
		res.status = 416;
		res.set_header("Content-Range", "bytes */"+std::to_string(svi->file_size_bytes));
		free(svi);
		free(buf);
		return;
	}
	if(bTotal > bufSize){
		retStatusCode = 206;
		bEndIdx = bStartIdx + bufSize-1;
		bTotal = bufSize;
	}
	else if(bStartIdx == 0 && (bEndIdx == svi->file_size_bytes-1)){
		retStatusCode = 200;
	}
	else{
		retStatusCode = 206;
	}

	HANDLE hFile = CreateFileW(
		absoluteVideoPath.c_str(),
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);

	if(hFile == INVALID_HANDLE_VALUE){
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(mapGetLastError()) + "}";
		free(svi);
		free(buf);
		res.status = 500;
		res.set_content(response, "application/json");
		return;
	}

	LARGE_INTEGER dst;
	dst.QuadPart = bStartIdx;

	if(!SetFilePointerEx(hFile, dst, NULL, FILE_BEGIN)){
		free(svi);
		free(buf);
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(VENCE_UNKNOWN_FILE_ERROR) + "}";
		res.status = 500;
		res.set_content(response, "application/json");
		return;
	}

	DWORD bRead = 0;
	if(!ReadFile(hFile, buf, (DWORD)bTotal, &bRead, NULL)){
		std::string response = "{\"status\": false, \"errCode\": " + std::to_string(mapGetLastError()) + "}";
		free(svi);
		free(buf);
		res.status = 500;
		res.set_content(response, "application/json");
		return;
	}

	std::string out = "requested: " + rangeHeader + " bRead: " + std::to_string(bRead);
	OutputDebugStringA(out.c_str());

	CloseHandle(hFile);
	res.status = retStatusCode;
	std::string contentType = this->getMimeType(svi->fileExtension);
	res.set_content((const char*)buf, bRead, contentType);
	if(retStatusCode == 206){
		res.headers.erase("Content-Range");
		res.set_header("Content-Range", "bytes " + std::to_string(bStartIdx) + "-" + std::to_string(bStartIdx + bRead - 1) + "/" + std::to_string(svi->file_size_bytes));
	}
	res.set_header("Accept-Ranges", "bytes");
	OutputDebugStringA(("after set_content: body.size()=" +
    std::to_string(res.body.size()) +
    ", Content-Length=" + res.get_header_value("Content-Length")).c_str());
	free(svi);
	free(buf);
	return;
}
void VenceServer::setVideoDuration(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	INT64 id = 0;
	INT64 duration = 0;
	d.Parse(req.body.c_str(), req.body.length());
	if(d.HasParseError()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.IsObject()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("id")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.HasMember("duration")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(d["id"].IsInt64()){
		id = d["id"].GetInt64();
	}
	else if(d["id"].IsInt()){
		id = (INT64)d["id"].GetInt();
	}
	else{
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(d["duration"].IsInt64()){
		duration = d["duration"].GetInt64();
	}
	else if(d["duration"].IsInt()){
		duration = d["duration"].GetInt();
	}
	else{
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	int status = this->db->setVideoDuration(id, duration);
	if(status != DB_OK){
		std::wstring out = L"dbcode: " + std::to_wstring(status);
		OutputDebugStringW(out.c_str());
		setResFailCode(res, 500, mapDBCodes(status));
		return;
	}
	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}
void VenceServer::setVideoPreview(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");
	if(id.empty()){
		setResFailCode(res, 400, VENCE_ID_NOT_PRESENT);
		return;
	}
	INT64 iid;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	BYTE* preview = (BYTE*)req.body.data();
	size_t bPreview = req.body.size();
	std::wstring absoluteSaveDir = cwd;
	absoluteSaveDir += L"previews\\";
	std::wstring absoluteSavePath = absoluteSaveDir + std::to_wstring(iid) + L".vp";

	HANDLE hSaveFile = INVALID_HANDLE_VALUE;
	bool tried = false;

	retry:{
		if((hSaveFile = CreateFileW(absoluteSavePath.c_str(), GENERIC_WRITE | GENERIC_READ, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)) == INVALID_HANDLE_VALUE){
			int err = GetLastError();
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
			OutputDebugStringW(absoluteSaveDir.c_str());
			OutputDebugStringW(absoluteSavePath.c_str());
			ReturnCodes rc = mapGetLastError();
			setResFailCode(res, 500, rc);
			return;
		}
	}

	DWORD totalWrote = 0;
	DWORD wrote = 0;
	int emptyIters = 0;
	while(totalWrote < bPreview && WriteFile(hSaveFile, (preview + totalWrote), (bPreview - totalWrote), &wrote, NULL)){
		if(wrote == 0){
			if(emptyIters > 2){break;}
			emptyIters++;
		}
		totalWrote += wrote;
		wrote = 0;
	}
	CloseHandle(hSaveFile);
	if(totalWrote != bPreview){
		ReturnCodes rc = mapGetLastError();
		//Записать ошибку в бд
		int dbStatus = this->db->setHasPreview(iid, false);
		if(dbStatus != DB_OK){
			setResFailCode(res, 500, mapDBCodes(dbStatus));
			return;
		}
		dbStatus = this->db->updateVideoState(iid, VIDEO_PREVIEW_LOAD_FAIL, 1, rc);
		if(dbStatus != DB_OK){
			setResFailCode(res, 500, mapDBCodes(dbStatus));
			return;
		}
		//Отправить ошибку
		setResFailCode(res, 500, rc);
		return;
	}

	int dbStatus = this->db->setHasPreview(iid, true);
	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}
	ReturnCodes status = this->setNextUploadStep(iid);
	if(status != VENCE_OK){
		setResFailCode(res, 500, status);
	}
	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}
ReturnCodes VenceServer::setNextUploadStep(INT64 videoId){
	UploadStateInfo* usi = NULL;
	int dbStatus = this->db->getVideoUploadStateInfo(videoId, &usi);
	if(dbStatus != DB_OK){
		return mapDBCodes(dbStatus);
	}

	if((usi->has_preview) == FALSE){
		dbStatus = this->db->updateVideoState(videoId, VIDEO_PREVIEW_LOAD_PENDING, 0, VIDEO_EMPTY_ERROR);
		if(dbStatus != DB_OK){
			return mapDBCodes(dbStatus);
		}
	}
	else if((usi->has_meta) == FALSE){
		dbStatus = this->db->updateVideoState(videoId, VIDEO_META_LOAD_PENDING, 0, VIDEO_EMPTY_ERROR);
		if(dbStatus != DB_OK){
			return mapDBCodes(dbStatus);
		}
	}
	else{
		dbStatus = this->db->updateVideoState(videoId, VIDEO_DONE, 0, VIDEO_EMPTY_ERROR);
		if(dbStatus != DB_OK){
			return mapDBCodes(dbStatus);
		}
	}
	return VENCE_OK;
}
void VenceServer::getVideoRecord(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");
	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
	}

	Video* v = NULL;
	int dbStatus = this->db->getVideoById(iid, &v);
	if(dbStatus != DB_OK){
		if(v->url != NULL){free(v->url);}
		if(v->absolute_path != NULL){free(v->absolute_path);}
		if(v != NULL){free(v);}
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	std::string jsonStr = "{\"status\": true, \"video\": {";
	jsonStr += "\"id\": " + std::to_string(v->id);
	jsonStr += ", \"name\": \"";

	std::string name = v->name;
	int status = escJson(name);
	if(status != VENCE_OK){
		if(v->url != NULL){free(v->url);}
		if(v->absolute_path != NULL){free(v->absolute_path);}
		if(v){free(v);}
		res.status = 500;
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}

	jsonStr += name;
	jsonStr += "\", \"origin_type\": " + std::to_string(v->origin_type);
	jsonStr += ", \"url\": ";

	std::string url = v->url;
	status = escJson(url);
	if(status != VENCE_OK){
		if(v->url){free(v->url);}
		if(v->absolute_path){free(v->absolute_path);}
		if(v){free(v);}
		res.status = 500;
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}
	if(url.empty()){
		jsonStr += "null";
	}
	else{
		jsonStr += "\"";
		jsonStr += url;
		jsonStr += "\"";
	}

	jsonStr += ", \"absolute_path\": ";

	std::string absolute_path = v->absolute_path;
	status = escJson(absolute_path);
	if(status != VENCE_OK){
		if(v->url){free(v->url);}
		if(v->absolute_path){free(v->absolute_path);}
		if(v){free(v);}
		res.status = 500;
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}
	if(absolute_path.empty()){
		jsonStr += "null";
	}
	else{
		jsonStr += "\"";
		jsonStr += absolute_path;
		jsonStr += "\"";
	}
	
	jsonStr += ", \"file_extension\": \"";
	jsonStr += v->file_extension;
	jsonStr += "\", \"file_size_bytes\": " + std::to_string(v->file_size_bytes);
	jsonStr += ", \"has_preview\": ";
	jsonStr += (v->has_preview == TRUE ? "true" : "false");
	jsonStr += ", \"has_meta\": ";
	jsonStr += (v->has_meta == TRUE ? "true" : "false");
	jsonStr += ", \"duration_ms\": " + std::to_string(v->duration_ms);
	jsonStr += ", \"state\": " + std::to_string(v->state);
	jsonStr += ", \"error\": ";
	jsonStr += (v->error == TRUE ? "true" : "false");
	jsonStr += ", \"error_type\": " + std::to_string(v->error_type);
	jsonStr += ", \"codec\": " + std::to_string(v->codec);
	jsonStr += ", \"recode_recommended\": ";
	jsonStr += (v->recode_recommended == TRUE ? "true" : "false");
	jsonStr += ", \"is_encrypted\": ";
	jsonStr += (v->is_encrypted == TRUE ? "true" : "false");
	jsonStr += ", \"updated_at\": " + std::to_string(v->updated_at);
	jsonStr += "}}";
	
	res.status = 200;
	res.set_content(jsonStr, "application/json");
	if(v->url){free(v->url);}
	if(v->absolute_path){free(v->absolute_path);}
	free(v);
	return;
}
void VenceServer::setVideoMeta(const httplib::Request& req, httplib::Response& res){
	std::string videoId = req.path_params.at("id");
	if(videoId.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	INT64 ivideoId = 0;
	try{
		ivideoId = std::stoll(videoId);
	}
	catch(std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	if(d.HasParseError()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("name") || !d.HasMember("tags") || !d.HasMember("notes")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d["name"].IsString() || !d["tags"].IsArray() || !d["notes"].IsArray()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	const char* name = d["name"].GetString();
	UINT nameLen = d["name"].GetStringLength();
	if(nameLen == 0){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	UINT cTags = d["tags"].Size();
	UINT cNotes = d["notes"].Size();
	auto tags = d["tags"].GetArray();
	auto notes = d["notes"].GetArray();

	INT64* tagIds = NULL;
	INT64* noteIds = NULL;
	if(cTags != 0){
		tagIds = (INT64*)malloc(sizeof(INT64)*cTags);
		if(tagIds == NULL){
			setResFailCode(res, 500, VENCE_NO_MEMORY);
			return;
		}
	}
	if(cNotes != 0){
		noteIds = (INT64*)malloc(sizeof(INT64)*cNotes);
		if(noteIds == NULL){
			if(tagIds != NULL){free(tagIds);}
			setResFailCode(res, 500, VENCE_NO_MEMORY);
			return;
		}
	}

	for(UINT i = 0; i < cTags; i++){
		if(!tags[i].IsInt64()){
			if(tagIds){free(tagIds);}
			if(noteIds){free(noteIds);}
			setResFailCode(res, 400, VENCE_BAD_INPUT);
			return;
		}
		tagIds[i] = tags[i].GetInt64();
	}
	for(UINT i = 0; i < cNotes; i++){
		if(!notes[i].IsInt64()){
			if(tagIds){free(tagIds);}
			if(noteIds){free(noteIds);}
			setResFailCode(res, 400, VENCE_BAD_INPUT);
			return;
		}
		noteIds[i] = notes[i].GetInt64();
	}

	std::wstring tagsOut = L"tagIds: ";
	for(UINT i = 0; i < cTags; i++){
		tagsOut += std::to_wstring(tagIds[i]);
		tagsOut += L",";
	}

	std::wstring notesOut = L"noteIds: ";
	for(UINT i = 0; i < cNotes; i++){
		notesOut += std::to_wstring(noteIds[i]);
		notesOut += L",";
	}

	OutputDebugStringW(tagsOut.c_str());
	OutputDebugStringW(notesOut.c_str());

	SetVideoMeta svm;
	svm.name = name;
	svm.bName = nameLen;
	svm.cNotes = cNotes;
	svm.cTags = cTags;
	svm.noteIds = noteIds;
	svm.tagIds = tagIds;
	svm.videoId = ivideoId;
	int dbStatus = this->db->setVideoMeta(&svm);

	if(tagIds){free(tagIds);}
	if(noteIds){free(noteIds);}
	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	ReturnCodes rc = this->setNextUploadStep(ivideoId);
	if(rc != VENCE_OK){
		setResFailCode(res, 500, rc);
		return;
	}

	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}
void VenceServer::getVideoNotes(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");

	if(id.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	
	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	BYTE* buf = NULL;
	INT64 cNotes = 0;
	size_t minLength = 0;

	DynamicNote* dn;

	int dbStatus = this->db->getVideoNotes(iid, &buf, &cNotes, &minLength);
	if(dbStatus != DB_OK){
		free(buf);
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	if(cNotes == 0){
		free(buf);
		res.status = 200;
		res.set_content("{\"status\": true, \"notes\": {}}", "application/json");
		return;
	}
	
	std::string json;
	std::string text;
	json.reserve(minLength);
	text.reserve(MAX_NOTE_LENGTH);
	json = "{\"status\": true, \"notes\": {";

	size_t offset = 0;
	for(INT64 i = 0; i < cNotes; i++){
		dn = (DynamicNote*)(buf + offset);
		offset += sizeof(DynamicNote);

		if(i != 0){json += ",";}

		json += "\"" + std::to_string(dn->id) + "\": {";
		json += "\"text\": \"";
		
		text.clear();
		text.append((char*)buf+offset, dn->cText);
		ReturnCodes status = escJson(text);
		if(status != VENCE_OK){
			free(buf);
			setResFailCode(res, 500, status);
			return;
		}
		json += text;

		json += "\", \"created_at\": ";
		json += std::to_string(dn->created_at*1000);
		json += "}";

		offset += dn->cText;
		offset = (offset + 7) & ~7;
	}

	json += "}}";

	if(buf){free(buf);}
	res.status = 200;
	res.set_content(json, "application/json");
	return;
}
void VenceServer::getVideoTags(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");
	if(id.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	size_t minLen;
	INT64 cTags = 0;
	BYTE* buf = NULL;

	int dbStatus = this->db->getVideoTags(iid, &buf, &cTags, &minLen);
	if(dbStatus != DB_OK){
		free(buf);
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	if(cTags == 0){
		res.status = 200;
		res.set_content("{\"status\": true, \"tags\": {}}", "application/json");
		return;
	}
	
	std::string json;
	std::string name;
	json.reserve(minLen);
	name.reserve(MAX_TAG_NAME_CHARS-1);

	json = "{\"status\": true, \"tags\": {";

	DynamicTag* dt;
	size_t offset = 0;
	for(INT64 i = 0; i < cTags; i++){
		dt = (DynamicTag*)(buf+offset);
		if(i != 0){json += ",";}
		json += "\"" + std::to_string(dt->id) + "\": {\"created_at\":";
		json += std::to_string(dt->created_at*1000);
		
		name.clear();
		name.append((const char*)(buf+offset+sizeof(DynamicTag)), dt->bName);
		ReturnCodes status = escJson(name);
		if(status != VENCE_OK){
			free(buf);
			setResFailCode(res, 500, status);
			return;
		}
		json += ",\"name\": \"" + name + "\"}";
		offset += sizeof(DynamicTag) + ((dt->bName + 7) & ~7);
	}

	json += "}}";

	free(buf);
	res.status = 200;
	res.set_content(json, "application/json");
	return;
}

void VenceServer::getNote(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");

	if(id.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	Note n;
	int dbStatus = this->db->getNoteByID(iid, &n);

	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	std::string jsonStr = "{\"status\": true, \"note\": {";
	jsonStr += "\"id\": " + std::to_string(n.id);
	jsonStr += ",\"text\": \"";

	std::string text = n.text;
	int status = escJson(text);
	if(status != VENCE_OK){
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}
	jsonStr += text;
	jsonStr += "\",\"created_at\": " + std::to_string(n.created_at);
	jsonStr += "}}";

	res.status = 200;
	res.set_content(jsonStr, "application/json");
	return;
}
void VenceServer::insertNote(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	if(d.HasParseError()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.IsObject()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("text")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d["text"].IsString()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	const char* noteText = d["text"].GetString();
	UINT noteLen = d["text"].GetStringLength();

	if(noteLen >= MAX_NOTE_LENGTH || noteLen < 1){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 returnId = -1;

	int status = this->db->insertNote(noteText, &returnId);
	if(status != DB_OK){
		setResFailCode(res, 500, mapDBCodes(status));
		return;
	}
	if(returnId == -1){
		setResFailCode(res, 500, VENCE_DB_GENERAL_ERROR);
		return;
	}

	std::string jsonStr = "{\"status\": true, \"returnId\": " + std::to_string(returnId) + "}";
	res.status = 200;
	res.set_content(jsonStr, "application/json");
	return;
}
void VenceServer::deleteNote(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");

	if(id.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	int dbStatus = this->db->deleteNote(iid);
	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}
void VenceServer::batchDeleteNote(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	if(d.HasParseError()){
		OutputDebugStringW(L"has parse error");
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.IsObject()){
		OutputDebugStringW(L"!isobject");
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("ids") || !d["ids"].IsArray()){
		OutputDebugStringW(L"!hasmember ids or ids is not array");
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	const rapidjson::Value& arr = d["ids"];
	const UINT len = arr.Size();
	if(len == 0 || len > 1000){
		OutputDebugStringW(L"len == 0 or len > 1000");
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	INT64* ids = (INT64*)malloc(sizeof(INT64)*len);
	if(ids == NULL){
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}

	for(UINT i = 0; i < len; i++){
		const rapidjson::Value& v = arr[i];
		if(!v.IsInt64()){
			OutputDebugStringW(L"v is not int64");
			free(ids);
			setResFailCode(res, 400, VENCE_BAD_INPUT);
			return;
		}
		ids[i] = v.GetInt64();
		if(ids[i] <= 0){
			OutputDebugStringW(L"v <= 0");
			free(ids);
			setResFailCode(res, 400, VENCE_BAD_INPUT);
			return;
		}
	}

	int dbStatus = this->db->batchDeleteNote(ids, len);
	free(ids);
	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}
void VenceServer::editNote(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");
	if(id.empty()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	if(d.HasParseError()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("text")){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d["text"].IsString()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	const char* text = d["text"].GetString();
	UINT textLen = d["text"].GetStringLength();

	if(textLen < 1 && textLen > 1024){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	int dbStatus = this->db->editNote(iid, text, textLen);
	if(dbStatus != DB_OK){
		setResFailCode(res, 500, mapDBCodes(dbStatus));
		return;
	}

	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}

void VenceServer::getPreview(const httplib::Request& req, httplib::Response& res){
	std::string id = req.path_params.at("id");
	INT64 iid = 0;
	try{
		iid = std::stoll(id);
	}
	catch(const std::exception&){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	std::wstring absolutePreviewPath = cwd;
	absolutePreviewPath += L"previews/";
	absolutePreviewPath += std::to_wstring(iid) + L".vp";

	HANDLE hPreview = CreateFileW(
		absolutePreviewPath.c_str(),
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	if(hPreview == INVALID_HANDLE_VALUE){
		setResFailCode(res, 500, mapGetLastError());
		return;
	}

	BYTE* buf;
	DWORD bufSize = TO_BYTES(1); //1mb
	DWORD read = 0;
	DWORD totalRead = 0;

	buf = (BYTE*)malloc(bufSize);
	if(buf == NULL){
		CloseHandle(hPreview);
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}
	BOOL readStatus = FALSE;
	while((readStatus = ReadFile(hPreview, (buf + totalRead), (bufSize - totalRead), &read, NULL)) != FALSE && read > 0){
		totalRead += read;
		if(bufSize == totalRead){
			BYTE* newBuf = (BYTE*)realloc(buf, bufSize*2);
			if(newBuf == NULL){
				free(buf);
				CloseHandle(hPreview);
				setResFailCode(res, 500, VENCE_NO_MEMORY);
				return;
			}
			bufSize = bufSize*2;
			buf = newBuf;
		}
	}
	if(readStatus == FALSE){
		setResFailCode(res, 500, mapGetLastError());
		free(buf);
		CloseHandle(hPreview);
		return;
	}
	
	res.set_content((const char*)buf, totalRead, "image/webp");
	free(buf);
	CloseHandle(hPreview);
	return;
}

void VenceServer::getIntegrations(const httplib::Request& req, httplib::Response& res){

	Integrations* INTEGRATIONS_INFO = (Integrations*)malloc(sizeof(Integrations));
	if(INTEGRATIONS_INFO == NULL){
		setResFailCode(res, 500, VENCE_NO_MEMORY);
		return;
	}
	this->api->fillIntegrations(INTEGRATIONS_INFO);

	std::string json = "{\"status\": true, \"integrations\": {";

	json += "\"ffmpeg_state\": " + std::to_string(INTEGRATIONS_INFO->ffmpeg_state);
	json += ",\"ffmpeg_version\": \"";
	json += INTEGRATIONS_INFO->ffmpeg_version;
	json += "\", \"ytdlp_state\": " + std::to_string(INTEGRATIONS_INFO->ytdlp_state);
	json += ", \"ytdlp_version\": \"";
	json += INTEGRATIONS_INFO->ytdlp_version;
	json += "\", \"whisper_state\": " + std::to_string(INTEGRATIONS_INFO->whisper_state);
	json += ", \"whisper_version\": \"";
	json += INTEGRATIONS_INFO->whisper_version;
	
	json += "\"}}";

	res.status = 200;
	res.set_content(json, "application/json");
	free(INTEGRATIONS_INFO);
	return;
}
void VenceServer::getVersion(const httplib::Request& req, httplib::Response& res){
	std::string json = "{\"status\": true, \"version\": \"";
	json += VENCE_VERSION;
	json += "\"}";

	res.status = 200;
	res.set_content(json, "application/json");
	return;
}

void VenceServer::getSettings(const httplib::Request& req, httplib::Response& res){
	SettingsPublicView spv;

	this->settingsController->getSettings(&spv);

	std::string json;
	json.reserve(1024);
	json += "{\"status\": true, \"settings\": {";
	json += "\"asideOpened\": ";
	json += spv.aside_opened ? "true" : "false";
	json += ",\"theme\": ";
	json += spv.theme ? "1" : "0";
	json += ",\"autoplay\": ";
	json += spv.autoplay ? "true" : "false";
	json += ",\"maxVideoResolution\": ";
	json += std::to_string(spv.maxVideoResolution);
	json += "}}";

	res.status = 200;
	res.set_content(json, "application/json");
	return;
}
void VenceServer::updateSettings(const httplib::Request& req, httplib::Response& res){
	rapidjson::Document d;
	d.Parse(req.body.c_str(), req.body.length());

	if(d.HasParseError()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.IsObject()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("asideOpened") || !d["asideOpened"].IsBool()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.HasMember("theme") || !d["theme"].IsInt()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}
	if(!d.HasMember("autoplay") || !d["autoplay"].IsBool()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	if(!d.HasMember("maxVideoResolution") || !d["maxVideoResolution"].IsInt()){
		setResFailCode(res, 400, VENCE_BAD_INPUT);
		return;
	}

	SettingsPublicView spv;

	spv.aside_opened = d["asideOpened"].GetBool();
	spv.autoplay = d["autoplay"].GetBool();
	spv.theme = (UCHAR)d["theme"].GetInt();
	spv.maxVideoResolution = d["maxVideoResolution"].GetInt();

	ReturnCodes status = this->settingsController->updateSettings(&spv);

	if(status != VENCE_OK){
		setResFailCode(res, 500, status);
		return;
	}

	res.status = 200;
	res.set_content("{\"status\": true}", "application/json");
	return;
}

void VenceServer::sendIndex(const httplib::Request& req, httplib::Response& res){
	HANDLE hFile = CreateFileW(
		L"index.html",
		GENERIC_READ,
		FILE_SHARE_READ,
		NULL,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	if(hFile == INVALID_HANDLE_VALUE){
		MessageBoxW(NULL, L"Ошибка", L"Не удалось открыть index.html файл", MB_OK | MB_ICONERROR);
		exit(1);
	}
	
	LARGE_INTEGER fSize;
	GetFileSizeEx(hFile, &fSize);

	int bufSize = (fSize.QuadPart+1)*sizeof(char);

	std::string response;
	response.reserve(fSize.QuadPart);

	char buf[8192];

	DWORD bRead = 1;
	while(ReadFile(hFile, buf, sizeof(buf), &bRead, NULL) && bRead > 0){
		response.append(buf, bRead);
	}

	res.status = 200;
	res.set_content(response, "text/html; charset=utf-8");
	CloseHandle(hFile);
}

int VenceServer::startServer(){
	
	// int boundPort = this->server.bind_to_any_port("127.0.0.1");
	int boundPort = 5440;
	this->server.bind_to_port("127.0.0.1", boundPort);
	if(boundPort < 0){
		return SRV_NO_PORT;
	}

	this->server.Get("/tags/count", [this](const httplib::Request& req, httplib::Response& res){
		this->getTagsCount(req, res);
	});
	this->server.Get("/tags/search", [this](const httplib::Request& req, httplib::Response& res){
		this->searchTags(req, res);
	});
	this->server.Get("/tags/exists", [this](const httplib::Request& req, httplib::Response& res){
		this->tagExists(req, res);
	});
	this->server.Get("/tags/:id", [this](const httplib::Request& req, httplib::Response& res){
		this->getTagsById(req, res);
	});
	this->server.Get("/tags", [this](const httplib::Request& req, httplib::Response& res){
		this->getTagsList(req, res);
	});
	this->server.Post("/tags", [this](const httplib::Request& req, httplib::Response& res){
		this->insertTags(req, res);
	});
	this->server.Put("/tags", [this](const httplib::Request& req, httplib::Response& res){
		this->updateTags(req, res);
	});
	this->server.Delete("/tags/:id", [this](const httplib::Request& req, httplib::Response& res){
		this->deleteTags(req, res);
	});
	this->server.Put("/videos/duration", [this](const httplib::Request& req, httplib::Response& res){
		return this->setVideoDuration(req, res);
	});
	this->server.Get("/videos/:id/stream", [this](const httplib::Request& req, httplib::Response& res){
		return this->getVideoStream(req, res);
	});
	this->server.Put("/videos/:id/preview", [this](const httplib::Request& req, httplib::Response& res){
		return this->setVideoPreview(req, res);
	});
	this->server.Get("/videos/:id", [this](const httplib::Request& req, httplib::Response& res){
		return this->getVideoRecord(req, res);
	});
	this->server.Get("/videos/:id/notes", [this](const httplib::Request& req, httplib::Response& res){
		return this->getVideoNotes(req, res);
	});
	this->server.Get("/videos/:id/tags", [this](const httplib::Request& req, httplib::Response& res){
		return this->getVideoTags(req, res);
	});
	this->server.Post("/videos/:id/meta", [this](const httplib::Request& req, httplib::Response& res){
		return this->setVideoMeta(req, res);
	});
	this->server.Get("/previews/:id", [this](const httplib::Request& req, httplib::Response& res){
		return this->getPreview(req, res);
	});

	this->server.Get("/notes/:id", [this](const httplib::Request& req, httplib::Response& res){
		return this->getNote(req, res);
	});
	this->server.Post("/notes", [this](const httplib::Request& req, httplib::Response& res){
		return this->insertNote(req, res);
	});
	this->server.Delete("/notes/:id", [this](const httplib::Request& req, httplib::Response& res){
		return this->deleteNote(req, res);
	});
	this->server.Delete("/notes", [this](const httplib::Request& req, httplib::Response& res){
		return this->batchDeleteNote(req, res);
	});
	this->server.Put("/notes/:id", [this](const httplib::Request& req, httplib::Response& res){
		return this->editNote(req, res);
	});

	this->server.Get("/videos", [this](const httplib::Request& req, httplib::Response& res){
		if(req.has_param("uploading")){
			this->getUploadingVideos(req, res);
		}
		if(req.has_param("error")){
			this->getErrorVideos(req, res);
		}
	});

	this->server.Get("/integrations", [this](const httplib::Request& req, httplib::Response& res){
		this->getIntegrations(req, res);
	});
	this->server.Get("/version", [this](const httplib::Request& req, httplib::Response& res){
		this->getVersion(req, res);
	});

	this->server.Get("/settings", [this](const httplib::Request& req, httplib::Response& res){
		this->getSettings(req, res);
	});
	this->server.Put("/settings", [this](const httplib::Request& req, httplib::Response& res){
		this->updateSettings(req, res);
	});

	this->server.Get("/", [this](const httplib::Request& req, httplib::Response& res){
		this->sendIndex(req, res);
	});

	this->serverThread = std::thread([this]{this->server.listen_after_bind();});
	this->server.wait_until_ready();

	return boundPort;
}