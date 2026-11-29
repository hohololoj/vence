import { API, VenceError, type Note, type NoteID, type VideoID } from "./api";
import type { ComposerType } from "./composer";
import { ErrorController, MAX_NOTE_LENGTH, MIN_NOTE_LENGTH } from "./errorController";
import type { NotificationController } from "./notificationController";

export class NotesController{

	private errorController!: ErrorController;
	private notificationController!: NotificationController;
	private api!: API;

	constructor(private readonly composer: ComposerType){
		this.errorController = composer.errorController;
		this.notificationController = composer.notificationController;
		this.api = composer.api;
	}

	private trimValidateNote(rawNote: string): string | false{
		const trimNote = rawNote.trim();
		if(trimNote.length < MIN_NOTE_LENGTH){
			const errRes = this.errorController.getErrText(VenceError.VENCE_NOTE_TOO_SHORT);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}
		if(trimNote.length > MAX_NOTE_LENGTH){
			const errRes = this.errorController.getErrText(VenceError.VENCE_NOTE_TOO_LONG);
			if (errRes.show) {
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}
		return trimNote;
	}

	async addNote(rawNote: string): Promise<false | number>{
		const trimNote = this.trimValidateNote(rawNote);
		if(trimNote === false){return false;}

		const res = await this.api.createNote(rawNote);
		
		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}

		return res.returnId;
	}
	async getNote(id: number): Promise<Note | false>{
		const res = await this.api.getNote(id);

		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}
		
		return res.note;
	}
	async deleteNote(id: number): Promise<boolean>{
		const res = await this.api.deleteNote(id);

		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
		}

		return res.status;
	}
	async editNote(id: number, text: string): Promise<boolean>{
		const res = await this.api.editNote(text, id);

		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text)
			}
		}

		return res.status;
	}
	async getVideoNotes(videoId: VideoID): Promise<{[key: NoteID]: {text: string, created_at: number}}>{
		const response = await this.api.getVideoNotes(videoId);
		
		if(!response.status){
			const errRes = this.errorController.getErrText(response.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return {};
		}

		return response.notes;
	}

}