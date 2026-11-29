import { reactive } from "vue";
import type { ComposerType } from "./composer";
import type { ErrorController } from "./errorController";
import type { UIController } from "./uiController";
import type { API } from "./api";

export const enum NotificationTypes{
	ERROR = 1,
	OK = 2,
	WARN = 3,
	ATTENTION = 4,
	INFO = 5
}

interface NotificationAction{
	text: string;
	cb: () => void
}
interface NotificationActions{
	action: NotificationAction | false;
	cancel: string | false;
}

export interface Notification{
	type: NotificationTypes;
	title: string;
	message: string;
	actions: NotificationActions;
}

interface NotificationState{
	notifications: Notification[];
}

export class NotificationController{
	
	private uiController: UIController;
	private errorController: ErrorController;
	private api: API;
	private counter: number = 0;
	private state: NotificationState;

	constructor(composer: ComposerType){
		this.uiController = composer.uiController;
		this.errorController = composer.errorController;
		this.api = composer.api;
		this.state = reactive<NotificationState>({
			notifications: []
		});

		this.api.setErrorHandler(this.onError);
	}

	onError = (errCode: number) => {
		const errResponse = this.errorController.getErrText(errCode);
		if(errResponse.show){
			this.showErrorNotification(errResponse.text);
		}
	}

	deleteNotification(idx: number){
		this.state.notifications.splice(idx, 1);
	}

	showNotification(notification: Notification){
		this.state.notifications.push(notification);
	}
	showErrorNotification(message: string, title = "Ошибка"){
		const notification: Notification = {
			title,
			message,
			type: NotificationTypes.ERROR,
			actions: {
				action: false,
				cancel: false
			}
		}
		this.state.notifications.push(notification);
	}

	getNotificationsState(): Readonly<NotificationState>{
		return this.state;
	}
}