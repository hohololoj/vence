import { reactive } from "vue";
import type { CommonStatusResponse, ComposerType } from "./composer";
import { Integrations, IntegrationStates, type API } from "./api";
import type { ErrorController } from "./errorController";
import type { NotificationController } from "./notificationController";

interface IntegrationsState{
	[Integrations.INTEGRATION_FFMPEG]:{
		state: IntegrationStates;
		version: string;
	}
	[Integrations.INTEGRATION_YTDLP]:{
		state: IntegrationStates;
		version: string;
	}
	[Integrations.INTEGRATION_WHISPER]:{
		state: IntegrationStates;
		version: string;
	}

	currentPercents: number;
	currentLoaded: number;
	currentTotal: number;
	currentSpeed: string;
}

export class IntegrationsController{

	private api: API;
	private errorController: ErrorController;
	private notificationController: NotificationController;

	private state!: IntegrationsState;

	constructor(
		private readonly composer: ComposerType
	){
		this.api = composer.api;
		this.errorController = composer.errorController;
		this.notificationController = composer.notificationController;
	}

	async handleIntegrationAction(id: string, action: string){
		const hash = action+id;
		switch(hash){
			case 'downloadffmpeg': {
				this.state[Integrations.INTEGRATION_FFMPEG].state = IntegrationStates.DOWNLOADING;
				this.api.downloadFfmpeg();
				break;
			}
			case 'deleteffmpeg': {
				await this.api.deleteFfmpeg();
				await this.syncState();
				break;
			}
			case 'cancelffmpeg': {
				await this.api.cancelFfmpeg();
				this.state[Integrations.INTEGRATION_FFMPEG].state = IntegrationStates.NOT_INSTALLED;
				break;
			}
			case 'downloadytdlp': {
				this.state[Integrations.INTEGRATION_YTDLP].state = IntegrationStates.DOWNLOADING;
				this.api.downloadYtdlp();
				break;
			}
			case 'deleteytdlp': {
				await this.api.deleteYtdlp();
				await this.syncState();
				break;
			}
			case 'cancelytdlp': {
				await this.api.cancelYtdlp();
				this.state[Integrations.INTEGRATION_YTDLP].state = IntegrationStates.NOT_INSTALLED;
				break;
			}
		}
	}

	onIntegrationLoaded = (integration: Integrations, status: boolean) => {
		this.state[integration].state = status ? IntegrationStates.INSTALLED : IntegrationStates.ERROR;
		this.state.currentPercents = 0;
		this.state.currentLoaded = 0;
		this.state.currentTotal = 0;
		this.state.currentSpeed = '0MB/s';
		this.syncState();
	}
	onUpdateIntegrationProgress = (integration: Integrations, progress_percents: number, cCurrent: number, cTotal: number, speed: string) => {
		this.state.currentPercents = progress_percents;
		this.state.currentLoaded = cCurrent;
		this.state.currentTotal = cTotal;
		this.state.currentSpeed = speed;
	}

	private async syncState(){
		const response = await this.api.getIntegrationsInfo();
		console.log(response);
		if(!response.status){
			return {status: false, message: 'Не удалось получить информацию об интеграциях'};
		}

		Object.assign(this.state, {
			[Integrations.INTEGRATION_FFMPEG]:{
				state: response.integrations.ffmpeg_state,
				version: response.integrations.ffmpeg_version
			},
			[Integrations.INTEGRATION_YTDLP]:{
				state: response.integrations.ytdlp_state,
				version: response.integrations.ytdlp_version
			},
			[Integrations.INTEGRATION_WHISPER]:{
				state: response.integrations.whisper_state,
				version: response.integrations.whisper_version
			},
		})
	}

	async init(): Promise<CommonStatusResponse>{

		this.state = reactive<IntegrationsState>({
			[Integrations.INTEGRATION_FFMPEG]:{
				state: 0,
				version: ''
			},
			[Integrations.INTEGRATION_YTDLP]:{
				state: 0,
				version: ''
			},
			[Integrations.INTEGRATION_WHISPER]:{
				state: 0,
				version: ''
			},
			currentPercents: 0,
			currentLoaded: 0,
			currentTotal: 0,
			currentSpeed: '0MB/s',
		});

		await this.syncState();

		this.api.registerUpdateIntegrationProgressCallback(this.onUpdateIntegrationProgress);
		this.api.registerOnIntegrationLoadedCallback(this.onIntegrationLoaded);

		return{status: true}
	}

	getIntegrationsState(): Readonly<IntegrationsState>{
		return this.state;
	}
}