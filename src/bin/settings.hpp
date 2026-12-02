#pragma once
#include "win_prelude.h"
#include "db.hpp"
#include "returnCodes.hpp"

#define SETTINGS_MASK_SIZE 8

#define THEME_DARK 0
#define THEME_BRIGHT 1

enum class FlagBitOffset{
	ASIDE_STATE = 0,
	THEME = 1,
	AUTOPLAY = 2
};

struct SettingsData{
	BYTE mask[SETTINGS_MASK_SIZE];
	int maxVideoResolution;
};
struct SettingsPublicView{
	bool aside_opened;
	UCHAR theme;
	bool autoplay;
	int maxVideoResolution;
};

class SettingsController{

	private:

		VenceDB* db;
		SettingsData* settingsData = NULL;

		bool getBitValue(FlagBitOffset bitNum);
		void setBitValue(FlagBitOffset bitNum, UCHAR value, BYTE arr[SETTINGS_MASK_SIZE]);

	public:

		SettingsController(VenceDB* db);
		~SettingsController();

		ReturnCodes init();
		void getSettings(SettingsPublicView* spv);
		ReturnCodes updateSettings(SettingsPublicView* spv);

};