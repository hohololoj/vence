import { reactive } from "vue";
import type { CommonStatusResponse, ComposerType } from "./composer";
import { Themes, type API, type Settings } from "./api";
import type { ErrorController } from "./errorController";
import type { NotificationController } from "./notificationController";

export const enum DownloadQuality{
	BEST = 0,
	Q2160 = 2,
	Q1440 = 3,
	Q1080 = 4,
	Q720 = 5,
	Q480 = 6,
	Q360 = 7,
}
export const DownloadQualityTextRU: Record<DownloadQuality | string, string> = {
	[DownloadQuality.BEST]: 'Лучшее доступное',
	[DownloadQuality.Q2160]: '2160p',
	[DownloadQuality.Q1440]: '1440p',
	[DownloadQuality.Q1080]: '1080p',
	[DownloadQuality.Q720]: '720p',
	[DownloadQuality.Q480]: '480p',
	[DownloadQuality.Q360]: '360p'
}

type SettingsState = Settings;

export class SettingsController{

	private api: API;
	private errorController: ErrorController;
	private notificationController: NotificationController;
	private state!: SettingsState;

	constructor(
		private readonly composer: ComposerType
	){
		this.api = composer.api;
		this.errorController = composer.errorController;
		this.notificationController = composer.notificationController;
	}

	async init(): Promise<CommonStatusResponse>{

		const response = await this.api.getSettings();
		if(!response.status){
			return {
				status: false,
				message: 'couldnt get settings from server'
			}
		}

		const settings = response.settings;

		this.state = reactive<SettingsState>({
			theme: settings.theme,
			autoplay: settings.autoplay,
			asideOpened: settings.asideOpened,
			maxVideoResolution: settings.maxVideoResolution
		});

		return{
			status: true
		}
	}

	private async updateSettings(settings: Settings): Promise<boolean>{
		const response = await this.api.updateSettings(settings);
		if(!response.status){
			const errRes = this.errorController.getErrText(response.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}
		return true;
	}

	async switchTheme(setTheme: Themes){
		if(setTheme === this.state.theme){return;}

		const prev = this.state.theme;
		this.state.theme = setTheme;
		const res = await this.updateSettings(this.state);
		if(!res){this.state.theme = prev;}
	}
	async switchAsideOpened(){
		const prev = this.state.asideOpened;
		this.state.asideOpened = !this.state.asideOpened;
		const res = await this.updateSettings(this.state);
		if(!res){this.state.asideOpened = prev;}
	}
	async switchAutoplay(){
		const prev = this.state.autoplay;
		this.state.autoplay = !this.state.autoplay;
		const res = await this.updateSettings(this.state);
		if(!res){this.state.autoplay = prev;}
	}
	async setMaxVideoResolution(q: DownloadQuality){
		const prev = this.state.maxVideoResolution;
		this.state.maxVideoResolution = q;
		const res = await this.updateSettings(this.state);
		if(!res){this.state.maxVideoResolution = prev;}
	}

	getSettingsState(): Readonly<SettingsState>{
		return this.state;
	}

}