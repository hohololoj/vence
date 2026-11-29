import type { ComposerType } from "./composer";
import type { UIController } from "./uiController";

//Modals enum: Dialogs + 1000
export const enum Dialogs{
	DELETE_TAG = 1,
}

interface DialogResponseSuccess{
	chosen: "cancel" | "action" | 'none';
	errors: false;
}
interface DialogResponseFail{
	errors: true;
	errMessage: string;
}
type DialogResponse = DialogResponseSuccess | DialogResponseFail;

export class DialogController{

	private uiController: UIController;
	private resolve: ((value: DialogResponse) => void) | null = null;

	constructor(composer: ComposerType){
		this.uiController = composer.uiController;
	}

	confirm(dialog: Dialogs): Promise<DialogResponse>{
		if(this.resolve !== null){
			this.resolve({errors: true, errMessage: 'Неожиданный resolver'});
		}

		const dialogToModalMap = dialog+1000;
		this.uiController.showModal(dialogToModalMap);

		return new Promise((resolve) => {
			this.resolve = resolve;
		})
	}

	private closeModal(){
		this.uiController.hideModal();
	}

	onAction() {
		this.closeModal();

		if (this.resolve) {
			const response: DialogResponse = {
				chosen: 'action',
				errors: false,
			};
			this.resolve(response);
			this.resolve = null;
		}
	}
	onCancel() {
		this.closeModal();

		if (this.resolve) {
			const response: DialogResponse = {
				chosen: 'cancel',
				errors: false,
			};
			this.resolve(response);
			this.resolve = null;
		}
	}
	onError(err: string) {
		this.closeModal();

		if (this.resolve) {
			const response: DialogResponse = {
				errors: true,
				errMessage: err
			};
			this.resolve(response);
			this.resolve = null;
		}
	}

}