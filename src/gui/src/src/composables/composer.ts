import { reactive } from "vue";
import { ModalsList, UIController } from "./uiController";
import { API } from "./api";
import { ClipboardController } from "./clipboardController";
import { LoaderController } from "./loaderController";
import { HintManager } from "./hintManager";
import { TagsController } from "./tagsController";
import { DialogController } from "./dialogController";
import { NotificationController } from "./notificationController";
import { ErrorController } from "./errorController";
import { VideoPlayer } from "./videoPlayer";
import { NotesController } from "./notesController";
import { SettingsController } from "./settingsController";
import { IntegrationsController } from "./integrationsController";

interface AppInfo{
	cVideos: number;
	sizeMB: number;
	version: string;
}

interface GlobalState{
	appInfo: AppInfo;
}

interface CommonStatusResponseStringFail{
	status: false;
	message: string;
}
interface CommonStatusResponseCodeFail{
	status: false;
	errCode: number;
}
interface CommonStatusResponseSuccess{
	status: true;
}
export type CommonStatusResponse = CommonStatusResponseStringFail | CommonStatusResponseSuccess;
export type CommonStatusResponseCode = CommonStatusResponseCodeFail | CommonStatusResponseSuccess;
export type WithSuccessData<T extends object> = CommonStatusResponseCodeFail | (CommonStatusResponseSuccess & T);

class Composer{

	private initError: string;
	private state: GlobalState;
	uiController!: UIController;
	dialogController!: DialogController;
	api!: API;
	tagsController!: TagsController;
	clipboardController!: ClipboardController;
	loaderController!: LoaderController;
	hintManager!: HintManager;
	notificationController!: NotificationController;
	errorController!: ErrorController;
	videoPlayer!: VideoPlayer;
	notesController!: NotesController;
	settingsController!: SettingsController;
	integrationsController!: IntegrationsController;

	constructor(){
		this.initError = '';
		this.state = reactive<GlobalState>({
			appInfo: {
				cVideos: 12,
				sizeMB: 4403.2,
				version: 'v0.1.0'
			}
		})
	}

	private onDrag = (e: DragEvent) =>{
		const types = Array.from(e.dataTransfer?.types ?? [])
  		const isFileDrag = types.includes('Files')
  		if (!isFileDrag) return 
		this.uiController.showModal(ModalsList.DRAG)
		this.api.handleDrag();
	}

	private initDragEvent = () => {
		document.addEventListener('dragover', this.onDrag);
	}

	async init(): Promise<boolean>{
		this.api = new API();
		const apiInit = this.api.init();
		if(!apiInit.status){
			this.initError = apiInit.message;
			return false;
		}
		const appVersion = await this.api.getAppVersion();
		if(!appVersion.status){
			this.initError = "Не удалось получить версию приложения";
			return false;
		}
		this.state.appInfo.version = appVersion.version;
		
		this.uiController = new UIController(this);
		this.errorController = new ErrorController();
		this.notificationController = new NotificationController(this);
		this.dialogController = new DialogController(this);
		this.tagsController = new TagsController(this);
		this.clipboardController = new ClipboardController();
		this.loaderController = new LoaderController(this);
		this.hintManager = new HintManager();
		this.videoPlayer = new VideoPlayer();
		this.notesController = new NotesController(this);

		this.settingsController = new SettingsController(this);
		const settingsInit = await this.settingsController.init();
		if(!settingsInit.status){
			this.initError = settingsInit.message;
			return false;
		}

		this.integrationsController = new IntegrationsController(this);
		const integrationsInit = await this.integrationsController.init();
		if(!integrationsInit.status){
			this.initError = integrationsInit.message;
			return false;
		}

		this.initDragEvent();
		return true;
	}
	getInitError(): string{
		return this.initError;
	}
	getGlobalState(): Readonly<GlobalState>{
		return this.state;
	}

}

export const composer = new Composer();
export type ComposerType = Composer;