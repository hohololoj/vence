import { reactive } from "vue";
import type { ComposerType } from "./composer";

export const enum ScreensList{
	LIBRARY = 1,
	LOADER = 2,
	MANAGER = 3,
	TAGS = 4,
	SETTINGS = 5,
	PREVIEW = 6,
	META_INFO = 7,
};

export const enum ModalsList{
	NOTHING = 0,
	DRAG = 1,
	ADD_TAG = 2,
}

interface UIState{
	asideOpened: boolean;
	currentActiveScreen: ScreensList;
	activeModal: ModalsList
}

export class UIController{

	private readonly composer: ComposerType;
	private state: UIState;

	constructor(composer: ComposerType){
		this.composer = composer;
		this.state = reactive<UIState>({
			asideOpened: true,
			currentActiveScreen: ScreensList.SETTINGS,
			activeModal: ModalsList.NOTHING,
		})
		this.composer.api.registerDragLeaveCallback(this.onDragLeave);
		this.composer.api.registerDropCallback(this.onDrop);
	}

	private onDragLeave = (e: MessageEvent) => {
		this.hideModal();
	}
	private onDrop = (e: MessageEvent) => {
		this.hideModal();
		this.setActiveScreen(ScreensList.LOADER);
	}

	toggleAside(){
		this.state.asideOpened = !this.state.asideOpened;
	}
	setActiveScreen(screen: ScreensList){
		this.state.currentActiveScreen = screen;
	}

	showModal(modal: ModalsList){
		this.state.activeModal = modal;
	}
	hideModal(){
		this.state.activeModal = ModalsList.NOTHING
	}

	getUIState(): Readonly<UIState>{
		return this.state;
	}

}