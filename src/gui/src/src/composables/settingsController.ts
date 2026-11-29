import { reactive } from "vue";
import type { CommonStatusResponse, ComposerType } from "./composer";

export const enum Themes{
	DARK = 1,
	BRIGHT = 2
}

export const enum DownloadQuality{
	BEST = 1,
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

interface SettingsState{
	theme: Themes;
	autoplay: boolean;
	downloadQuality: DownloadQuality;
}

export class SettingsController{

	private state!: SettingsState;

	constructor(
		private readonly composer: ComposerType
	){
		
	}

	async init(): Promise<CommonStatusResponse>{

		this.state = reactive<SettingsState>({
			theme: Themes.BRIGHT,
			autoplay: false,
			downloadQuality: DownloadQuality.BEST
		});

		return{
			status: true
		}
	}

	async switchTheme(setTheme: Themes){
		if(setTheme === this.state.theme){return}
		this.state.theme = setTheme
	}

	getSettingsState(): Readonly<SettingsState>{
		return this.state;
	}

	switchAutoplay(){
		this.state.autoplay = !this.state.autoplay;
	}
	setDownloadQuality(q: DownloadQuality){
		this.state.downloadQuality = q;
	}

}