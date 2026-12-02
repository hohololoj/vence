#include "win_prelude.h"
#include "settings.hpp"

SettingsController::SettingsController(VenceDB* db){
	this->db = db;
}
SettingsController::~SettingsController(){}

bool SettingsController::getBitValue(FlagBitOffset bitNum){
	int byteIdx = (int)bitNum >> 3;
	int bitIdx = (int)bitNum & 7;

	return (settingsData->mask[byteIdx] >> bitIdx) & 1u;
}
void SettingsController::setBitValue(FlagBitOffset bitNum, UCHAR value, BYTE arr[SETTINGS_MASK_SIZE]){
	int byteIdx = (int)bitNum >> 3;
	int bitIdx = (int)bitNum & 7;

	if(value){
		arr[byteIdx] |= (1u << bitIdx);
	}
	else{
		arr[byteIdx] &= ~(1u << bitIdx);
	}
	return;
}

ReturnCodes SettingsController::init(){
	SettingsData* sd = (SettingsData*)malloc(sizeof(SettingsData));
	if(sd == NULL){
		return VENCE_NO_MEMORY;
	}

	SettingsDBView sdbv;
	int dbStatus = this->db->getSettings(&sdbv);
	if(dbStatus != DB_OK){
		free(sd);
		return mapDBCodes(dbStatus);
	}

	memcpy((sd->mask+0), &(sdbv.mask1), sizeof(INT64));
	sd->maxVideoResolution = sdbv.maxVideoResolution;

	this->settingsData = sd;
	return VENCE_OK;
}

void SettingsController::getSettings(SettingsPublicView* spv){
	spv->aside_opened = this->getBitValue(FlagBitOffset::ASIDE_STATE);
	spv->theme = this->getBitValue(FlagBitOffset::THEME);
	spv->autoplay = this->getBitValue(FlagBitOffset::AUTOPLAY);
	spv->maxVideoResolution = this->settingsData->maxVideoResolution;
}
ReturnCodes SettingsController::updateSettings(SettingsPublicView* spv){
	SettingsDBView sdbv;
	
	sdbv.maxVideoResolution = spv->maxVideoResolution;

	BYTE mask[SETTINGS_MASK_SIZE] = {0};
	
	this->setBitValue(FlagBitOffset::ASIDE_STATE, spv->aside_opened, mask);
	this->setBitValue(FlagBitOffset::THEME, spv->theme, mask);
	this->setBitValue(FlagBitOffset::AUTOPLAY, spv->autoplay, mask);

	memcpy(&(sdbv.mask1), mask, sizeof(INT64));

	int dbStatus = this->db->updateSettings(&sdbv);
	if(dbStatus != DB_OK){
		return mapDBCodes(dbStatus);
	}

	memcpy(this->settingsData->mask, mask, SETTINGS_MASK_SIZE);
	this->settingsData->maxVideoResolution = spv->maxVideoResolution;

	return VENCE_OK;
}
