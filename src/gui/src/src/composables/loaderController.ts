import { reactive } from "vue";
import { TLDS } from "../util/TLDSet";
import { Origins, VenceError, VideoStates, type API, type NewUploadTask, type Tag, type UpdateUploadVideoData, type UpdateVideo, type Video, type VideoID } from "./api";
import type { ComposerType } from "./composer";
import type { ErrorController } from "./errorController";
import { ScreensList, type UIController } from "./uiController";
import type { NotificationController } from "./notificationController";

export const enum ValidationState{
	ERR = 1,
	OK = 0,
	EMPTY = -1
};

interface LoaderState{
	searchbarValue: string;
	validationState: ValidationState;
	uploadVideos: Record<VideoID, LoaderVideo>;
	errorVideos: Record<VideoID, Video>;
}

export interface LoaderVideo extends Video{
	progress_percents: number;
	cStart: number | null; //Сделано чего-то
	cEnd: number | null; //Всего сделать чего-то
	countPoints: string | null; //Единица измерения этого чего-то
	speed: number | null;
	speedPoints: string | null;
	etaSec: number | null;
}

export interface UpdateVideoMeta{
	video_id: VideoID;
	name: string;
	tags: string[];
	notes: number[];
}

interface SearchObject{
	type: "url" | "path" | "unknown";
	value: string;
}

interface PreviewSelectedResponse{
	action: 'select';
	preview: Blob;
	duration_ms: number;
}
interface PreviewCanceledResponse{
	action: 'cancel';
}
type PreviewPickerResponse = PreviewSelectedResponse | PreviewCanceledResponse;
type PreviewPickerResponseCallback = (preview: PreviewPickerResponse) => PreviewPickerResponse;

interface FillMetaSuccess{
	status: true;
}
interface FillMetaCancel{
	status: false;
}
type FillMetaResponse = FillMetaSuccess | FillMetaCancel;
type FillMetaReponseCallback = (res: FillMetaCancel) => FillMetaCancel;

interface PreviewSelectTask{
	id: VideoID,
	resolver: (res: PreviewPickerResponse) => void;
}

export class LoaderController{

	private state: LoaderState;
	private el: HTMLTextAreaElement | null = null;
	private api: API;
	private uiController: UIController;
	private notificationController: NotificationController;
	private errorController: ErrorController;
	private pendingProgress = new Map<VideoID, number>;
	private asyncTask: PreviewSelectTask | null = null;
	private loadingMetaVideoId: VideoID | null = null;

	constructor(composer: ComposerType){
		this.api = composer.api;
		this.errorController = composer.errorController;
		this.uiController = composer.uiController;
		this.notificationController = composer.notificationController;
		this.state = reactive<LoaderState>({
			searchbarValue: '',
			validationState: ValidationState.EMPTY,
			uploadVideos: {},
			errorVideos: {},
		})
		this.updateUploadsList();
		this.updateErrorsList();
		this.api.registerUpdateUploadCallback(this.updateUploadsCallback);
		this.api.registerUpdateLoadingStatusCallback(this.updateLoadingProgress);
		this.api.registerUpdateVideoStateCallback(this.updateVideoState);
		this.api.registerUpdateVideoPreviewStateCallback(this.updateVideoPreviewState);
		this.api.registerPushNewUploadTaskCallback(this.pushNewUploadTaskCallback);
		this.api.registerOrderDeleteUploadTaskCallback(this.deleteUploadCallback);
		this.api.registerOrderUpdateUploadVideoDataCallback(this.updateUploadVideoData);
	}

	useAsTextarea(el: HTMLTextAreaElement | null){this.el = el;}

	private updateUploadsCallback = async () => {
		await this.updateUploadsList();
	}
	private pushNewUploadTaskCallback = (task: NewUploadTask) => {
		console.log('pushNewUploadTaskCallback() call');
		console.log('data: ', task);
		if(this.state.uploadVideos[task.id] != undefined){return;}
		const newLoaderVideo: LoaderVideo = {
			progress_percents: 0,
			origin_type: task.origin_type,
			cEnd: null,
			codec: 0,
			countPoints: null,
			cStart: null,
			duration_ms: 0,
			error: false,
			error_type: 0,
			etaSec: null,
			file_extension: '',
			file_size_bytes: 0,
			has_meta: false,
			has_preview: false,
			is_encrypted: false,
			name: task.name,
			url: '',
			absolute_path: '',
			recode_recommended: false,
			speed: null,
			speedPoints: null,
			state: task.state,
			updated_at: task.updatedAt,
		}
		this.state.uploadVideos[task.id] = newLoaderVideo;
	}
	private deleteUploadCallback = (videoId: VideoID) => {
		console.log('deleteUploadCallback() call, id: ', videoId);
		if(this.state.uploadVideos[videoId]){
			delete this.state.uploadVideos[videoId];
		}
	}
	private updateUploadsList = async () => {
		const videos = (await this.api.getUploadingVideos());
		Object.keys(videos).forEach((key: VideoID) => {
			const extension = {
				progress_percents:  this.pendingProgress.get(key) ??
  									this.state.uploadVideos[key]?.progress_percents ??
  									0,
				cStart: null,
				cEnd: null,
				countPoints: null,
				speed: null,
				speedPoints: null,
				etaSec: null,	
			};
			videos[key] = {
				...videos[key],
				...extension
			}
		});
		this.state.uploadVideos = videos as unknown as Record<VideoID, LoaderVideo>;
	}
	private updateErrorsList = async () => {
		const res = await this.api.getErrorVideos();
		if(!res.status){
			const errRes = this.errorController.getErrText(res.errCode);
			if(errRes.show){
				this.notificationController.showErrorNotification(errRes.text);
			}
			return;
		}
		Object.assign(this.state.errorVideos, res.videos);
		console.log('state.errorVideos: ', this.state.errorVideos);
	}
	private updateLoadingProgress = (id: VideoID, percents: number) => {
		const video = this.state.uploadVideos[id];
		if(video){
			video.progress_percents = percents;
		}
		else{
			this.pendingProgress.set(id, percents);
		}
	}
	private updateVideoState = (updateVideo: UpdateVideo) => {
		if(updateVideo.error){
			const cpy = this.state.uploadVideos[updateVideo.id];
			Object.assign(cpy, updateVideo)
			delete this.state.uploadVideos[`${updateVideo.id}`];
			this.state.errorVideos[updateVideo.id] = cpy;
		}
		else{
			const video = this.state.uploadVideos[`${updateVideo.id}`];
			if(video){
				video.state = updateVideo.state;
				video.error = updateVideo.error;
				video.error_type = updateVideo.error_type;
			}
		}
	}
	private updateVideoPreviewState = (id: VideoID, has_preview: boolean) => {
		const video = this.state.uploadVideos[id];
		if(video){
			video.has_preview = has_preview;
		}
	}
	private updateUploadVideoData = (data: UpdateUploadVideoData) => {
		const {id, ...rest} = data;
		if(this.state.uploadVideos[id] != undefined){
			Object.assign(this.state.uploadVideos[id], rest);
		}
	} 

	private isPath(str: string): boolean{
		const lstr = str.toLowerCase();

		if(lstr.length <= 3){return false;}

		let isLocalPath = (
			lstr.charCodeAt(0) >= 'a'.charCodeAt(0) &&
			lstr.charCodeAt(0) <= 'z'.charCodeAt(0) &&
			lstr[1] === ':' &&
			(lstr[2] === '\\' || lstr[2] === '/')
		)

		let isUNCPath = (() => {

			if(!lstr.startsWith('\\\\')){return false;}
			
			let serverName = '';
			let shareName = '';
			let hasContent = false;

			let index = 2;
			while(index < lstr.length && (lstr[index] !== '\\' && lstr[index] !== '/')){
				serverName += lstr[index];
				index++;
			}
			index++;
			while(index < lstr.length && (lstr[index] !== '\\' && lstr[index] !== '/')){
				shareName += lstr[index];
				index++;
			}
			index++;
			hasContent = index < lstr.length;

			return(
				serverName.length > 0 &&
				shareName.length > 0 &&
				hasContent
			)
		})();

		return isLocalPath || isUNCPath;
	}
	private isURL(str: string){

		const lstr = str.toLowerCase();

		const validProtocols = new Set(['http', 'https']);
		const protocol = lstr.split('://').at(0);

		const hasProtocol = validProtocols.has(protocol || '');
		if(hasProtocol){
			return true;
		}

		let fullName = '';
		let index = 0;

		while(index < lstr.length && lstr[index] !== '/' && lstr[index] !== '?' && lstr[index] !== '#'){
			fullName += lstr[index];
			index++;
		}
		
		const splitted = fullName.split('.');
		let tld = splitted.at(-1);
		const name = splitted.at(-2);
		const port = tld?.split(':').at(-1);
		tld = tld?.split(':').at(0)

		if(!name || !tld){return false}

		const isWebSource =  name.length !== 0 && tld.length !== 0 && TLDS.has(tld);
		if(isWebSource){return true}

		return port && !Number.isNaN(Number(port));
	}
	private tokenize(nLine: string) {

		let buf = '';
		let peek = '';
		let line: SearchObject = {
			type: 'unknown',
			value: ''
		};
		let lines: SearchObject[] = [];
		let rejected: SearchObject[] = [];

		let index = 0;
		let peekIndex = 0;
		while (index < nLine.length) {
			buf = '';
			while (index < nLine.length && (nLine[index] === ' ' || nLine[index] === ';' || nLine[index] === ',')) { index++; }
			if (index >= nLine.length) { continue; }

			while (index < nLine.length && (nLine[index] !== ' ' && nLine[index] !== ';' && nLine[index] !== ',')) {
				buf += nLine[index];
				index++;
			}
			index++;
			peekIndex = index;

			while (peekIndex < nLine.length && (nLine[peekIndex] !== ' ' && nLine[peekIndex] !== ';' && nLine[peekIndex] !== ',')) {
				peek += nLine[peekIndex];
				peekIndex++;
			}

			if (this.isPath(buf)) {
				//buf - путь
				if (this.isPath(peek)) {
					//buf - путь
					//peek - путь
					if (line.value.length === 0) {
						//===КОНЕЧНЫЙ===
						//buf - новый путь
						//peek - следующий buf, будет путь
						lines.push({ type: 'path', value: buf });
						peek = '';
						peekIndex = 0;
						continue;
					}
					else {
						//===КОНЕЧНЫЙ===
						//line закончен
						//buf - новый путь
						//peek - следующий buf, будет путь
						lines.push(line);
						line = { type: 'path', value: '' }
						lines.push({ type: 'path', value: buf });
						peek = '';
						peekIndex = 0;
						continue;
					}
				}
				else {
					//buf - путь
					//peek - не путь
					if (this.isURL(peek)) {
						//buf - путь
						//peek - url
						if (line.value.length === 0) {
							//===КОНЕЧНЫЙ===
							//buf - новый путь
							//peek - следующий buf, будет url
							lines.push({ type: 'path', value: buf });
							peek = '';
							peekIndex = 0;
							continue;
						}
						else {
							//===КОНЕЧНЫЙ===
							//line закончен
							//buf - новый путь
							//peek - следующий buf, будет url
							lines.push(line);
							lines.push({ type: 'path', value: buf });
							peek = '';
							peekIndex = 0;
							continue;
						}
					}
					else {
						//buf - путь
						//peek - не путь, не url (продолжение buf)
						if (line.value.length === 0) {
							//===КОНЕЧНЫЙ===
							//line = путь buf+peek
							line = { type: 'path', value: (buf + (peek.length !== 0 ? (' ' + peek) : '')) };
							index = peekIndex;
							peek = '';
							index = peekIndex + 1;
							peekIndex = 0;
							continue;
						}
						else {
							//===КОНЕЧНЫЙ===
							//lines.push(line)
							//line = путь buf+peek
							lines.push(line);
							line = { type: 'path', value: (buf + (peek.length !== 0 ? (' ' + peek) : '')) };
							index = peekIndex;
							peek = '';
							peekIndex = 0;
							continue;
						}
					}
				}
			}
			else {
				//buf - не путь
				if (this.isURL(buf)) {
					//buf - url
					if (this.isPath(peek)) {
						//buf - url
						//peek - путь
						if (line.value.length === 0) {
							//===КОНЕЧНЫЙ===
							//lines.push(buf)
							lines.push({ type: 'url', value: buf });
							line = { type: 'unknown', value: '' }
							peek = '';
							peekIndex = 0;
							continue;
						}
						else {
							//===КОНЕЧНЫЙ===
							//lines.push(line)
							//lines.push(buf)
							lines.push(line);
							line = { type: 'unknown', value: '' }
							lines.push({ type: 'url', value: buf });
							peek = '';
							peekIndex = 0;
							continue;
						}
					}
					else {
						//buf - url
						//peek - не путь
						if (this.isURL(peek)) {
							//buf - url
							//peek - url
							if (line.value.length === 0) {
								//===КОНЕЧНЫЙ===
								//lines.push(buf)
								lines.push({ type: 'url', value: buf });
								line = { type: 'unknown', value: '' }
								peek = '';
								peekIndex = 0;
								continue;
							}
							else {
								//lines.push(line)
								//lines.push(buf)
								lines.push(line);
								line = { type: 'unknown', value: '' }
								lines.push({ type: 'url', value: buf });
								peek = '';
								peekIndex = 0;
								continue;
							}
						}
						else {
							//buf - url
							//peek - не путь, не url
							if (line.value.length === 0) {
								//===КОНЕЧНЫЙ===
								//line = (buf+peek)
								lines.push({ type: 'url', value: buf });
								line = { type: 'unknown', value: '' }
								peek = '';
								peekIndex = 0;
								continue;
							}
							else {
								//===КОНЕЧНЫЙ===
								//buf - url
								//peek - не путь, не url
								//lines.push(line)
								//line = buf+peek
								lines.push(line);
								line = { type: 'unknown', value: '' }
								lines.push({ type: 'url', value: buf });
								peek = '';
								peekIndex = 0;
								continue;
							}
						}
					}
				}
				else {
					//buf - не путь, не url
					if (line.value.length === 0) {
						//===КОНЕЧНЫЙ===
						rejected.push({ type: 'unknown', value: buf });
						peek = '';
						peekIndex = 0;
						continue;
					}
					else {
						//===КОНЕЧНЫЙ===
						//buf - часть прошлой строки
						line.value += (' ' + buf);
						peek = '';
						peekIndex = 0;
						continue;
					}
				}
			}
		}
		if (line.value.length !== 0) {
			lines.push(line);
		}

		return {
			lines: lines,
			rejected: rejected
		}

	}

	private validateInput(){
		if(!this.el){
			alert("Textarea не передан");
			return;
		}
		const nLines = this.el!.value.split('\n');
		const normalized = nLines.flatMap((nLine) => this.tokenize(nLine));

		const validateOk = normalized.every((item) => item.rejected.length === 0);

		if(!validateOk){
			this.state.validationState = ValidationState.ERR;
			return;
		}
		this.state.validationState = ValidationState.OK;

		const str = this.stringify(normalized);
		this.el.value = str;

		this.calcNewHeight()
	}
	private async startLoad(){
		const nLines = this.el!.value.split('\n');
		const normalized = nLines.flatMap((nLine) => this.tokenize(nLine));

		const validateOk = normalized.every((item) => item.rejected.length === 0);
		if(!validateOk){
			this.state.validationState = ValidationState.ERR;
			return;
		}

		const lines = [];
		for(let i = 0; i < normalized.length; i++){
			lines.push(...normalized[i].lines);
		}

		const urls = lines.filter((line) => line.type === "url");
		const paths = lines.filter((line) => line.type === 'path');

		const cleanUrls = urls
			.map(urlObj => urlObj.value.trim())
			.filter(url => url.length > 0);
		const urlsDoubleNullTerminated = cleanUrls.length > 0
			? cleanUrls.join('\n') + '\n\n'
			: '\n\n';

		const cleanPaths = paths
			.map(pathObj => pathObj.value.trim())
			.filter(path => path.length > 0);
		const pathsDoubleNullTerminated = cleanPaths.length > 0
			? cleanPaths.join('\n') + '\n\n'
			: '\n\n';

		await this.api.loadVideosFromURLs(urlsDoubleNullTerminated);
		await this.api.loadVideosFromPaths(pathsDoubleNullTerminated);
		
	}

	private stringify(strings: {lines: SearchObject[], rejected: SearchObject[]}[]): string{

		let pasteText = '';
		const lines = [];
		const rejected = [];

		for(let i = 0; i < strings.length; i++){
			lines.push(...strings[i].lines);
			rejected.push(...strings[i].rejected);
		}

		pasteText += lines.map(line => line.value.trim()).join(';\n') + (lines.length !== 0 ? ';\n' : '');
		pasteText += rejected.map(rejected => rejected.value.trim()).join(';\n') + (rejected.length !== 0 ? ';\n' : '');

		return pasteText;
	}
	private normalize(text: string){
		text = text.replace(/"'/g, '');
		const nLineSplitted = text.split('\n');
		const normalized = nLineSplitted.flatMap((nLine) => this.tokenize(nLine));
		
		return normalized;
	}
	private calcNewHeight(){
		if(this.el == null){
			alert("Произошла ошибка. Textarea не был передан");
			return
		}
		this.el.style.height = 'auto'          // сброс, чтобы scrollHeight был честным
  		this.el.style.height = Math.min(this.el.scrollHeight, 202) + 'px'
  		this.el.style.overflowY = this.el.scrollHeight > 202 ? 'auto' : 'hidden'
	}
	pasteHandler(e: ClipboardEvent){
		e.preventDefault();
		this.state.validationState = ValidationState.EMPTY;
		const currentStrings = this.el!.value;

		const pasteValue = e.clipboardData?.getData('text').trim().replaceAll(/\r/g, '') || '';
		if(pasteValue.length === 0){
			return
		}
		
		const currentNormalized = this.normalize(currentStrings);
		const normalized = this.normalize(pasteValue);

		const pasteText = this.stringify([...currentNormalized, ...normalized]);

		this.el!.value = pasteText;
		this.calcNewHeight();
	}
	inputHandler(e: InputEvent){
		this.state.validationState = ValidationState.EMPTY;
		this.calcNewHeight();
	}
	enterPressHandler(e: KeyboardEvent){
		e.preventDefault();
		if(!this.el){
			alert("Textarea не передан");
			return;
		}
		if(e.shiftKey){
			this.el.value = this.el.value + ';\n';
		}
		if(this.state.validationState === ValidationState.OK){
			this.startLoad();
		}
		else{
			this.validateInput();
		}
	}

	async selectPreview(id: VideoID){
		if(this.asyncTask){
			this.asyncTask.resolver({action: 'cancel'});
			this.asyncTask = null;
		}
		const promise = new Promise<PreviewPickerResponse>((resolve) => {
			this.asyncTask = {
				id,
				resolver: resolve
			}
		})
		this.uiController.setActiveScreen(ScreensList.PREVIEW);
		const previewPickResult = await (promise.then(res => res).catch(() => null));
		
		this.uiController.setActiveScreen(ScreensList.LOADER)

		if(previewPickResult === null){
			this.notificationController.showErrorNotification('Не удалось выбрать превью');
			console.error('Ошибка на стороне PreviewScreen');
			this.asyncTask = null;
			this.uiController.setActiveScreen(ScreensList.LOADER);
			return;
		}

		if(previewPickResult.action === 'cancel'){
			this.asyncTask = null;
			this.uiController.setActiveScreen(ScreensList.LOADER);
			return;
		}

		const preview = previewPickResult.preview;
		const duration = previewPickResult.duration_ms;

		const updateDurationStatus = await this.api.setVideoDuration(id, duration);
		if(updateDurationStatus !== VenceError.VENCE_OK){
			const resErr = this.errorController.getErrText(updateDurationStatus);
			if(resErr.show){
				this.notificationController.showErrorNotification(resErr.text, "Не удалось обновить длительность видео");
			}
		}

		const setPreviewStatus = await this.api.setVideoPreview(id, preview);
		if(setPreviewStatus !== VenceError.VENCE_OK){
			const resErr = this.errorController.getErrText(setPreviewStatus);
			if(resErr.show){
				this.notificationController.showErrorNotification(resErr.text, "Не удалось установить превью");
			}
		}
		
	}

	async setMeta(id: VideoID){
		this.loadingMetaVideoId = id;
		this.uiController.setActiveScreen(ScreensList.META_INFO);
	}

	async updateMeta(meta: UpdateVideoMeta): Promise<VenceError>{
		const tagsIds = meta.tags.map(id => Number(id));
		const videoId = parseInt(meta.video_id);
		if(isNaN(videoId)){
			return VenceError.VENCE_ID_NOT_PRESENT
		}
		const trimName = meta.name.trim();
		if(trimName.length === 0){
			return VenceError.VENCE_VIDEO_NAME_EMPTY
		}
		const res = await this.api.setVideoMeta({
			video_id: videoId,
			name: trimName,
			notes: meta.notes,
			tags: tagsIds
		})
		
		return res.status ? VenceError.VENCE_OK : res.errCode;
	}

	getLoaderState(): Readonly<LoaderState>{
		return this.state;
	}
	getProgressStatus(video: Video){
		if(video.error){
			return "error";
		}
		else if(video.state === VideoStates.DONE){
			return "done";
		}
		else{
			return "process";
		}
		
	}
	getProgressStatusText(video: Video){
		return this.errorController.getVideoStatusText(video.state);
	}
	getPreviewPickerTask(){
		return this.asyncTask;
	}
	getMetaVideoId(){
		return this.loadingMetaVideoId;
	}

	async callNativeFileDialog(){
		const paths = await this.api.openFileDialog();
		this.state.searchbarValue += paths.join(';\n');
		this.el!.value = this.state.searchbarValue;
	}
}