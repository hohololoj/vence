import { reactive } from "vue";
import type { ComposerType } from "./composer";
import { SortTypes, SortValues, VenceError, type AddTagResponse, type API, type GetTagsListServerResponse, type TagID, type VideoID } from "./api";
import type { UIController } from "./uiController";
import type { ErrorController } from "./errorController";
import { NotificationTypes, type NotificationController } from "./notificationController";

interface TagsState{
	tagsCount: number;
	sortType: SortTypes,
	sortValue: SortValues;
	searchStr: string;
	tags: GetTagsListServerResponse;
}

export class TagsController{

	private api: API;
	private state: TagsState; 
	private uiController: UIController;
	private errorController: ErrorController;
	private notificationController: NotificationController;

	constructor(composer: ComposerType){
		this.api = composer.api;
		this.uiController = composer.uiController;
		this.errorController = composer.errorController;
		this.notificationController = composer.notificationController;
		this.state = reactive<TagsState>({
			tagsCount: 0,
			sortType: SortTypes.ALPHABET,
			sortValue: SortValues.DESC,
			searchStr: '',
			tags: [],
		})
	}

	private async addTag(tag: string): Promise<AddTagResponse>{
		
		const normalizedTag = tag.toLowerCase().trim();
		if(normalizedTag.length > 256){
			this.notificationController.showNotification({
				actions: {action: false, cancel: false},
				type: NotificationTypes.WARN,
				message: "Максимальная длина тега 256 символов",
				title: "Некорректное название"
			})
			alert("Максимальная длина тега 256 символов");
			return {status: false, errCode: VenceError.VENCE_BAD_INPUT};
		}
		
		return this.api.addTag(normalizedTag);
	}

	async update(){
		const countResponse = await this.api.getTagsCount();
		this.state.tagsCount = countResponse.count;
	}
	async updateTags(){
		const tags = await this.api.getTags({
			sortType: this.state.sortType,
			sortValue: this.state.sortValue,
			searchStr: this.state.searchStr
		})
		this.state.tags = tags;
		this.update();
	}
	async getVideoTags(id: VideoID): Promise<{[key: TagID]: {created_at: number, name: string}}>{
		const res = await this.api.getVideoTags(id);

		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return {}
		}

		return res.tags;
	}

	async addTagFromModal(tag: string){
		const result = await this.addTag(tag);
		if(!result.status){
			const errRes = this.errorController.getErrText(result.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return;
		}
		else{
			this.uiController.hideModal();
			this.updateTags();
		}
	}

	async addTagGeneral(tag: string): Promise<false | number>{
		const result = await this.addTag(tag);
		if(!result.status){
			const errRes = this.errorController.getErrText(result.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return false;
		}
		else{
			return result.returnId;
		}
	}

	async deleteTag(id: number){
		const result = await this.api.deleteTag(id);
		if(!result.status){
			alert(result.message);
			return;
		}
		this.updateTags();
	}

	sortAlphabet(){
		if(this.state.sortType !== SortTypes.ALPHABET){
			this.state.sortType = SortTypes.ALPHABET;
			this.state.sortValue = SortValues.ASC;
		}
		else{
			switch(this.state.sortValue){
				case SortValues.ASC: {
					this.state.sortValue = SortValues.DESC;
					break;
				}
				case SortValues.DESC: {
					this.state.sortValue = SortValues.ASC;
					break;
				}
			}
		}
		this.updateTags();
	}
	sortDate(){
		if(this.state.sortType !== SortTypes.DATE){
			this.state.sortType = SortTypes.DATE;
			this.state.sortValue = SortValues.DESC;
		}
		else{
			switch(this.state.sortValue){
				case SortValues.ASC: {
					this.state.sortValue = SortValues.DESC;
					break;
				}
				case SortValues.DESC: {
					this.state.sortValue = SortValues.ASC;
					break;
				}
			}
		}
		this.updateTags();
	}

	getTagsState(): Readonly<TagsState>{
		return this.state;
	}

}