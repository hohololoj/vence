#include "win_prelude.h"
#define CPPHTTPLIB_NO_REGEX
#define CPPHTTPLIB_NO_ZLIB
#define CPPHTTPLIB_NO_OPENSSL
#define CPPHTTPLIB_NO_BROTLI
#include "httplib.h"
#include <thread>
#include "db.hpp"
#include "settings.hpp"

#define SRV_OK 0
#define SRV_NO_PORT -1

#define RANGE_INVALID 1
#define RANGE_PARSED 2
#define RANGE_INVALID_ALLOC 3

#define RANGE_NOT_FILLED -1

class VenceAPI;
#define INTEGRATION_VERSION_MAX_CHARS 64
struct Integrations{
	int ffmpeg_state;
	char ffmpeg_version[INTEGRATION_VERSION_MAX_CHARS];
	int ytdlp_state;
	char ytdlp_version[INTEGRATION_VERSION_MAX_CHARS];
	int whisper_state;
	char whisper_version[INTEGRATION_VERSION_MAX_CHARS];
};

extern WCHAR* cwd;
enum ReturnCodes;

struct ServerSettings{
	WCHAR* workpath;
};

struct RangeHeader{
	UINT64 bFromIdx;
	UINT64 bToIdx;
	BOOL isMultiPart;
};

int parseRange(std::string rangeHeader, RangeHeader** rh);
void setResFailCode(httplib::Response& res, int statusCode, ReturnCodes code);
void updateVideoState(INT64 videoId);

class VenceServer{

	private:

		WCHAR* workpath;
		httplib::Server server;
		std::thread serverThread;
		VenceDB* db;
		VenceAPI* api;
		SettingsController* settingsController;

		void getTagsList(const httplib::Request& req, httplib::Response& res);
		void getTagsCount(const httplib::Request& req, httplib::Response& res);
		void getTagsById(const httplib::Request& req, httplib::Response& res);
		void insertTags(const httplib::Request& req, httplib::Response& res);
		void updateTags(const httplib::Request& req, httplib::Response& res);
		void deleteTags(const httplib::Request& req, httplib::Response& res);
		void searchTags(const httplib::Request& req, httplib::Response& res);
		void tagExists(const httplib::Request& req, httplib::Response& res);

		void getUploadingVideos(const httplib::Request& req, httplib::Response& res);
		void getVideoStream(const httplib::Request& req, httplib::Response& res);
		void setVideoDuration(const httplib::Request& req, httplib::Response& res);
		void setVideoPreview(const httplib::Request& req, httplib::Response& res);
		ReturnCodes setNextUploadStep(INT64 videoId);
		void getVideoRecord(const httplib::Request& req, httplib::Response& res);
		void setVideoMeta(const httplib::Request& req, httplib::Response& res);
		void getVideoNotes(const httplib::Request& req, httplib::Response& res);
		void getVideoTags(const httplib::Request& req, httplib::Response& res);
		
		void getNote(const httplib::Request& req, httplib::Response& res);
		void insertNote(const httplib::Request& req, httplib::Response& res);
		void deleteNote(const httplib::Request& req, httplib::Response& res);
		void batchDeleteNote(const httplib::Request& req, httplib::Response& res);
		void editNote(const httplib::Request& req, httplib::Response& res);

		void getPreview(const httplib::Request& req, httplib::Response& res);

		void sendIndex(const httplib::Request& req, httplib::Response& res);
		void getIntegrations(const httplib::Request& req, httplib::Response& res);
		void getVersion(const httplib::Request& req, httplib::Response& res);
		
		void getSettings(const httplib::Request& req, httplib::Response& res);
		void updateSettings(const httplib::Request& req, httplib::Response& res);

	public: 

		VenceServer(ServerSettings* serverSettings, VenceDB* db, VenceAPI* api, SettingsController* settingsController);
		~VenceServer();

		int startServer();

};