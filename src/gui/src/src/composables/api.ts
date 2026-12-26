import type { CommonStatusResponse, CommonStatusResponseCode, WithSuccessData } from "./composer";

export const enum SortValues{
	DESC = 1,
	ASC = 2,
}
export const enum SortTypes{
	DATE = 1,
	ALPHABET = 2,
}

export const enum VenceError {
	// general 0
	VENCE_OK = 0,
	VENCE_NO_MEMORY = 1,
	VENCE_NO_SPACE = 2,
	VENCE_BAD_INPUT = 3,
	VENCE_NOT_FOUND = 4,
	VENCE_UNKNOWN_ORIGIN = 5,
	VENCE_NO_CWD = 6,
	VENCE_ID_NOT_PRESENT = 7,
	VENCE_ARCHIVE_CORRUPTED = 8,
	VENCE_NO_YTDLP = 9,
	VENCE_SETTINGS_NOT_FOUND = 10,

	// file validation 1000
	VENCE_FILE_EXTENSION_NOT_FOUND = 1001,
	VENCE_FILE_NAME_NOT_VALID = 1002,
	VENCE_FILE_NOT_VALID = 1003,
	VENCE_FILE_NOT_ACCESSIBLE = 1004,
	VENCE_FILE_BUSY = 1005,
	VENCE_COULDNT_CREATE_FILE = 1006,
	VENCE_COULDNT_COPY_FILE = 1007,
	VENCE_FILE_EXTENSION_TOO_LONG = 1008,
	VENCE_FILE_EMPTY = 1009,
	VENCE_FILE_NOT_FOUND = 1010,
	VENCE_COULDNT_DELETE_FOLDER = 1011,
	VENCE_COULDNT_CREATE_FOLDER = 1012,

	VENCE_UNKNOWN_FILE_ERROR = 1999,

	// db 2000
	VENCE_DB_BUSY = 2001,
	VENCE_DB_CORRUPT = 2002,
	VENCE_DB_READ_ONLY = 2003,
	VENCE_DB_CONSTRAINT = 2004,
	VENCE_DB_NOT_UNIQUE = 2005,
	VENCE_DB_UNEXPECTED_NULL = 2006,
	VENCE_DB_BAD_INPUT = 2007,
	VENCE_DB_MISUSE = 2008,
	VENCE_DB_NO_FOREIGN_KEY  = 2009,
	VENCE_DB_TAG_NOT_EXISTS  = 2010,
	VENCE_DB_NOTE_NOT_EXISTS = 2011,

	VENCE_DB_GENERAL_ERROR = 2999,

	//ui 3000
	VENCE_UNKNOWN_ERROR = 3000,
	VENCE_INVALID_OUTPUT = 3001,
	VENCE_NO_VIDEO_DIMENSIONS = 3002,
	VENCE_NO_CANVAS_2D = 3003,
	VENCE_NO_BLOB = 3004,
	VENCE_TAG_ALREADY_SELECTED = 3005,
	VENCE_VIDEO_NAME_EMPTY = 3006,
	VENCE_NOTE_TOO_SHORT = 3007,
	VENCE_NOTE_TOO_LONG = 3008,
	
	//http 4000
	VENCE_HTTP_INVALID_PARAMETER = 4001,
	VENCE_HTTP_INTERNAL_ERROR = 4002,
	VENCE_HTTP_INIT_FAILED = 4003,
	VENCE_HTTP_CONNECTION_FAILED = 4004,
	VENCE_HTTP_TIMEOUT = 4005,
	VENCE_HTTP_SSL_ERROR = 4006,
	VENCE_HTTP_REDIRECT_FAILED = 4007,
	VENCE_HTTP_INVALID_RESPONSE = 4008,
	VENCE_HTTP_ACCESS_DENIED = 4009,
	VENCE_HTTP_NOT_FOUND = 4010,
	VENCE_HTTP_TOO_MANY_REQUESTS = 4011,
	VENCE_HTTP_FOREIGN_SERVER_ERROR = 4012,
	VENCE_HTTP_REQUEST_REJECTED = 4013,

	// fatal
	VENCE_UNKNOWN = 9998,
	VENCE_FATAL = 9999,
}

export const enum VideoStates{
	EMPTY = -1,
	PRELOADING = 0,
	PRELOADED = 1,
	PRELOAD_FAIL = 2,
	DONE = 3,
	PREVIEW_PENDING = 4,
	PREVIEW_OK = 5,
	PREVIEW_FAIL = 6,
	META_PENDING = 7,
	META_OK = 8,
	META_FAIL = 9,
	VIDEO_DOWNLOAD_ERROR = 10,
	VIDEO_DOWNLOAD_PENDING = 11,
	VIDEO_DOWNLOADING = 12,
	VIDEO_DOWNLOADED = 13,
	VIDEO_PRELOAD_PENDING = 14
}

export const enum Integrations{
	INTEGRATION_FFMPEG = 1,
	INTEGRATION_YTDLP = 2,
	INTEGRATION_WHISPER = 3,
}

export const enum IntegrationStates{
	NOT_INSTALLED = 0,
	DOWNLOADING = 1,
	ERROR = 2,
	INSTALLED = 3
}

declare global {

	interface FerretBridge {
		handleDrag: () => void;
		openFileDialog: () => Promise<string[]>;
		setTrackUpload: (trackUpload: boolean) => void;
		downloadFfmpeg: () => Promise<boolean>;
		deleteFfmpeg: () => Promise<void>;
		cancelFfmpeg: () => Promise<void>;
		downloadYtdlp: () => Promise<boolean>;
		deleteYtdlp: () => Promise<void>;
		cancelYtdlp: () => Promise<void>;
		downloadWhisper: () => Promise<boolean>;
		downloadVideosFromUrls: (doubleNullTerminatedUrls: string) => Promise<VenceError>;
		downloadVideosFromPaths: (doubleNullTerminatedPaths: string) => Promise<VenceError>;
	}

	interface IWV2 {
		hostObjects: {
			ferret: FerretBridge
		};
		addEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
		removeEventListener(type: 'message', listener: (event: MessageEvent) => void): void;
		postMessage(message: any): void;
	}

	interface Chrome {
		webview: IWV2;
	}

	interface Window {
		chrome: Chrome;
	}

}

interface DragLeaveEvent{
	event: 'dragLeave';
}
interface DropEvent{
	event: 'drop';
}
interface ErrorEvent{
	event: 'error';
	errCode: number;
}
interface UpdateUploadsOrderEvent{
	event: 'updateUploadsOrder';
}
interface UpdateVideoStateEvent{
	event: 'updateVideoState';
	id: number;
	state: number;
	error: boolean;
	error_type: number;
}
interface UpdateVideoPreviewState{
	event: 'updateVideoPreviewState',
	videoId: number;
	has_preview: boolean;
}
type ID = number; type Percents = number;
interface UpdateLoadingProgressEvent{
	event: 'updateLoadingStatus';
	status: [ID, Percents];
}
interface UpdateIntegrationProgressEvent{
	event: 'updateIntegrationLoadingProgress';
	integration: number;
	progress_percents: number;
	cCurrent: number;
	cTotal: number;
	speed: string;
}
interface OnIntegrationLoadedEvent{
	event: 'onIntegrationLoaded';
	integration: Integrations;
	status: boolean;
}
export interface NewUploadTask{
	id: VideoID;
	name: string;
	state: VideoStates;
	updatedAt: number;
	origin_type: Origins;
}
interface OrderPushNewUploadTaskEvent{
	event: 'orderPushNewUploadTask';
	task: NewUploadTask;
}
interface OrderDeleteUploadTaskEvent{
	event: 'orderDeleteUploadTask';
	videoId: VideoID;
}
interface OrderUpdateUploadVideoData{
	event: 'orderUpdateUploadVideoData',
	data: UpdateUploadVideoData;
}
type PostMessageData = 
	DragLeaveEvent | DropEvent | ErrorEvent |
	UpdateUploadsOrderEvent | UpdateLoadingProgressEvent |
	UpdateVideoStateEvent | UpdateVideoPreviewState | UpdateIntegrationProgressEvent |
	OnIntegrationLoadedEvent | OrderPushNewUploadTaskEvent | OrderDeleteUploadTaskEvent |
	OrderUpdateUploadVideoData;

export type PostMessageCallback = (e: MessageEvent) => void;
export type ErrorHandlerCallback = (errCode: number) => void;
export type UpdateUploadCallback = () => void;
export type UpdateLoadingStatusCallback = (id: VideoID, percents: number) => void;
export type UpdateVideoStateCallback = (updateVideo: UpdateVideo) => void;
export type UpdateVideoPreviewStateCallback = (id: VideoID, has_preview: boolean) => void;
export type UpdateIntegrationProgressCallback = (integration: Integrations, progress_percents: number, cCurrent: number, cTotal: number, speed: string) => void;
export type OnIntegrationLoadedCallback = (integration: Integrations, status: boolean) => void;
export type OrderPushNewUploadTaskCallback = (task: NewUploadTask) => void;
export type OrderDeleteUploadTaskCallback = (videoId: VideoID) => void;
export type OrderUpdateUploadVideoDataCallback = (data: UpdateUploadVideoData) => void;

// Count Tags
interface TagsCountResponse{
	count: number;
}
interface TagsCountServerResponseFail{
	error: string;
}
interface TagsCountServerResponseSuccess{
	count: number;
}
type TagsCountServerResponse = TagsCountServerResponseFail | TagsCountServerResponseSuccess;

//Get Tags list
interface GetTagsListParams{
	sortType: SortTypes,
	sortValue: SortValues,
	searchStr: string;
}
export interface Tag{
	id: number;
	tag: string;
	created_at: number;
}
interface TagGroup{
	key: string;
	tags: Tag[];
}
export type GetTagsListServerResponse = TagGroup[];

export type AddTagResponse = WithSuccessData<{returnId: number}>
type GetSingleTagResponse = WithSuccessData<{tag: Tag}>;
type TagExistsResponse = WithSuccessData<{exists: boolean}>;
export type GetSettingsResponse = WithSuccessData<{settings: Settings}>

interface SearchTagResponse{
	[key: string]: Tag;
}
interface SearchTagsServerResponseSuccess{
	status: true;
	tags: SearchTagResponse;
}
interface SearchTagsServerResponseFail{
	status: false;
	errCode: number;
}
export type SearchTagsServerResponse = SearchTagsServerResponseSuccess | SearchTagsServerResponseFail;

export const enum Origins{
	FILE = 1,
	URL = 2
}

//Video
export interface Video{
	origin_type: Origins;
	name: string;
	url: string;
	absolute_path: string;
	file_extension: string;
	file_size_bytes: number;
	has_preview: boolean;
	has_meta: boolean;
	duration_ms: number;
	state: VideoStates;
	error: boolean;
	error_type: number;
	codec: number;
	recode_recommended: boolean;
	is_encrypted: boolean;
	updated_at: number;
}
export type UpdateUploadVideoData = Partial<Video> & {
	id: number;
}
export interface UpdateVideo{
	id: number;
	state: number;
	error: boolean;
	error_type: number;
}
interface VideoMeta{
	video_id: number;
	name: string;
	tags: number[];
	notes: number[];
}
export type VideoID = string;
export type NoteID = string;
export type TagID = string;
type VideosServerResponse = Record<VideoID, Video>;
type ErrorVideosResponse = WithSuccessData<{videos: VideosServerResponse}>;
interface UpdateVideoFieldGeneralSuccess{
	status: true;
}
interface UpdateVideoFieldGeneralFail{
	status: false;
	errCode: number;
}
type UpdateVideoFieldGeneral = UpdateVideoFieldGeneralSuccess | UpdateVideoFieldGeneralFail;
interface GetVideoSuccess{
	status: true;
	video: Video;
}
interface GetVideoFail{
	status: false;
	errCode: VenceError
}
type GetVideoResponse = GetVideoSuccess | GetVideoFail;

//Note
export interface Note{
	id: number;
	text: string;
	created_at: number;
}
type CreateNoteResponse = WithSuccessData<{returnId: number}>;
type GetNoteResponse = WithSuccessData<{note: Note}>;
type GetVideoNotesResponse = WithSuccessData<{notes: {[key: NoteID]: {text: string, created_at: number}}}>
type GetVideoTagsResponse = WithSuccessData<{tags: {[key: TagID]: {name: string, created_at: number}}}>

//Integrations
interface IntegrationInfo{
	ffmpeg_state: IntegrationStates;
	ffmpeg_version: string;
	ytdlp_state: IntegrationStates;
	ytdlp_version: string;
	whisper_state: IntegrationStates;
	whisper_version: string;
}
type GetIntegrationsInfoResponse = WithSuccessData<{integrations: IntegrationInfo}>;

//App version
interface AppVersion{
	version: string;
}
type GetAppVersionResponse = WithSuccessData<AppVersion>;

//Settings
export const enum Themes{
	DARK = 0,
	BRIGHT = 1
}
export interface Settings{
	asideOpened: boolean;
	theme: Themes;
	autoplay: boolean;
	maxVideoResolution: number;
}

export class API{

	private ferret!: FerretBridge;
	private dragLeaveCallback: PostMessageCallback | null = null;
	private dropCallback: PostMessageCallback | null = null;
	private errorCallback: ErrorHandlerCallback | null = null;
	private updateUploadCallback: UpdateUploadCallback | null = null;
	private updateLoadingStatusCallback: UpdateLoadingStatusCallback | null = null;
	private updateVideoStateCallback: UpdateVideoStateCallback | null = null;
	private updateVideoPreviewStateCallback: UpdateVideoPreviewStateCallback | null = null;
	private updateIntegrationProgressCallback: UpdateIntegrationProgressCallback | null = null;
	private onIntegrationLoadedCallback: OnIntegrationLoadedCallback | null = null;
	private pushNewUploadTaskCallback: OrderPushNewUploadTaskCallback | null = null;
	private orderDeleteUploadTaskCallback: OrderDeleteUploadTaskCallback | null = null;
	private orderUpdateUploadVideoDataCallback: OrderUpdateUploadVideoDataCallback | null = null;

	private searchTagAbortController: AbortController | null = null;

	constructor(){
		
	}

	private wvMessageHandler = (e: MessageEvent) => {
		const data = e.data as PostMessageData;
		switch(data.event){
			case 'dragLeave': {
				if(this.dragLeaveCallback){this.dragLeaveCallback(e)}
				break;
			}
			case 'drop': {
				if(this.dropCallback){this.dropCallback(e);}
				break;
			}
			case 'error':{
				const errCode = data.errCode;
				if(this.errorCallback){this.errorCallback(errCode)}
				console.error(errCode);
				console.log(data);
				break;
			}
			case 'updateLoadingStatus': {
				const [id, percents] = data.status;
				console.log(data);
				if(this.updateLoadingStatusCallback){
					this.updateLoadingStatusCallback(`${id}`, percents);
				}
				break;
			}
			case 'updateUploadsOrder': {
				if(this.updateUploadCallback){
					this.updateUploadCallback();
				}
				break;
			}
			case 'updateVideoState': {
				if(this.updateVideoStateCallback){
					const {event, ...rest} = data;
					this.updateVideoStateCallback(rest);
				}
				break;
			}
			case 'updateVideoPreviewState':{
				if(this.updateVideoPreviewStateCallback){
					const id: VideoID = `${data.videoId}`;
					this.updateVideoPreviewStateCallback(id, data.has_preview);
				}
				break;
			}
			case 'updateIntegrationLoadingProgress':{
				console.log(data);
				if(this.updateIntegrationProgressCallback){
					this.updateIntegrationProgressCallback(data.integration, data.progress_percents, data.cCurrent, data.cTotal, data.speed);
				}
				break;
			}
			case 'onIntegrationLoaded':{
				if(this.onIntegrationLoadedCallback){
					this.onIntegrationLoadedCallback(data.integration, data.status);
				}
				break;
			}
			case 'orderPushNewUploadTask':{
				console.log('event: orderPushNewUploadTask\ntask:',data.task);
				if(this.pushNewUploadTaskCallback){
					this.pushNewUploadTaskCallback(data.task);
				}
				break;
			}
			case 'orderDeleteUploadTask':{
				console.log('OrderDeleteUploadTaskCallback, videoId:', data.videoId);
				if(this.orderDeleteUploadTaskCallback){
					this.orderDeleteUploadTaskCallback(data.videoId);
				}
				break;
			}
			case 'orderUpdateUploadVideoData':{
				console.log('OrderUpdateUploadVideoDataCallback data: ', data.data);
				if(this.orderUpdateUploadVideoDataCallback){
					this.orderUpdateUploadVideoDataCallback(data.data);
				}
				break;
			}
			default: {
				console.error("Получен неизвестный ивент");
				console.log(e);
			}
		}
	}

	private async unwrapRes<T>(res: Response){
		return res.json().then(json => json as T).catch(() => null)
	}

	private unknownError(){
		return {status: false, errCode: VenceError.VENCE_UNKNOWN_ERROR} as {status: false, errCode: number};
	}

	init = (): CommonStatusResponse => {

		try{
			this.ferret = window.chrome.webview.hostObjects.ferret;
		}
		catch{
			return{
				status: false,
				message: 'ferret api не доступно'
			}
		}

		if(!this.ferret.handleDrag){return{status: false, message: 'ferret.handleDrag не предоставлен'}}

		if(!window.chrome || !window.chrome.webview){
			return{status: false, message: 'webview не предоставлен в window'}
		}
		window.chrome.webview.addEventListener('message', this.wvMessageHandler)

		return{status: true};
	}

	handleDrag(){
		this.ferret.handleDrag();
	}

	registerDragLeaveCallback(cb: PostMessageCallback){this.dragLeaveCallback = cb;}
	registerDropCallback(cb: PostMessageCallback){this.dropCallback = cb;}
	registerUpdateUploadCallback(cb: UpdateUploadCallback){this.updateUploadCallback = cb;}
	registerUpdateLoadingStatusCallback(cb: UpdateLoadingStatusCallback){this.updateLoadingStatusCallback = cb;}
	registerUpdateVideoStateCallback(cb: UpdateVideoStateCallback){this.updateVideoStateCallback = cb;}
	registerUpdateVideoPreviewStateCallback(cb: UpdateVideoPreviewStateCallback){this.updateVideoPreviewStateCallback = cb;}
	registerUpdateIntegrationProgressCallback(cb: UpdateIntegrationProgressCallback){this.updateIntegrationProgressCallback = cb;}
	registerOnIntegrationLoadedCallback(cb: OnIntegrationLoadedCallback){this.onIntegrationLoadedCallback = cb;}
	registerPushNewUploadTaskCallback(cb: OrderPushNewUploadTaskCallback){this.pushNewUploadTaskCallback = cb;}
	registerOrderDeleteUploadTaskCallback(cb: OrderDeleteUploadTaskCallback){this.orderDeleteUploadTaskCallback = cb;}
	registerOrderUpdateUploadVideoDataCallback(cb: OrderUpdateUploadVideoDataCallback){this.orderUpdateUploadVideoDataCallback = cb;}

	async getTagsCount(): Promise<TagsCountResponse>{

		const res = await fetch('/tags/count');
		const json = await(res.json().then(json => json as TagsCountServerResponse).catch(() => null));
		switch(res.status){
			case 500: {
				if(json !== null && 'error' in json){
					alert(`Ошибка: ${json.error}`);
					return {count: 0};
				}
				alert("Неизвестная ошибка");
				return {count: 0};
			}
			case 200: {
				if(json && 'count' in json){
					return {count: json.count}
				}
				alert("Ответ не содержит поля count");
				return {count: 0};
			}
			default: {
				alert("Некорректный ответ сервера /tags/count");
				return {count: 0};
			}
		}

	}
	async getTags(params: GetTagsListParams): Promise<GetTagsListServerResponse>{
		const url = `/tags?sortType=${params.sortType}&sortValue=${params.sortValue}${params.searchStr.length !== 0 ? `&searchStr=${params.searchStr}` : ''}`;
		const res = await fetch(url);

		switch(res.status as 200 | 400 | 500){
			case 200: {
				const json = await(res.json().then(json => json).catch(() => null)) as GetTagsListServerResponse | null;
				if(json !== null){
					return json
				}
				break;
			}
			case 400: {
				const json = await(res.json().then(json => json).catch(() => null)) as GetTagsListServerResponse | null;
				alert(`Ошибка bad request: ${JSON.stringify(json) ?? ''}`);
				break;
			}
			case 500: {
				const text = await(res.text().then(text => text).catch(() => null));
				alert(text ?? 'Неизвестная ошибка');
			}
		}
		return [];
	}
	async searchTags(input: string): Promise<SearchTagsServerResponse>{
		const trimInput = input.trim();
		if(trimInput.length === 0){
			return{
				status: false,
				errCode: VenceError.VENCE_NOT_FOUND
			}
		}

		if(this.searchTagAbortController !== null){
			this.searchTagAbortController.abort();
		}

		this.searchTagAbortController = new AbortController();

		const res = await (fetch(`/tags/search?input=${encodeURIComponent(trimInput)}`, {signal: this.searchTagAbortController.signal}).then(res => res).catch(() => null));

		if(res === null){
			return {status: true, tags: {}};
		}

		const json = await(res.json().then(json => json as SearchTagsServerResponse).catch(() => null));
		if(json == null){
			this.searchTagAbortController = null;
			return {
				status: false,
				errCode: VenceError.VENCE_UNKNOWN_ERROR
			}
		}

		this.searchTagAbortController = null;
		return json;
	}
	async addTag(tag: string): Promise<AddTagResponse>{
		const tagObj = {tag};
		const res = await fetch('/tags', {
			method: 'POST',
			body: JSON.stringify(tagObj)
		});
		
		const json = await(res.json().then(json => json as AddTagResponse).catch(() => null));
		if(json == null){
			return{
				status: false,
				errCode: VenceError.VENCE_UNKNOWN_ERROR
			}
		}

		return json;

	}
	async deleteTag(id: number): Promise<CommonStatusResponse>{
		const url = `/tags/${id}`;
		const res = await fetch(url, {
			method: 'DELETE'
		});
		switch(res.status as 400 | 500 | 200){
			case 400:{
				return {status: false, message: "id не предоставлен попробуйте снова"}
			}
			case 500: {
				return {status: false, message: "Ошибка бд"}
			}
			case 200: {
				return {status: true};
			}
		}
	}
	async getSingleTag(id: string): Promise<GetSingleTagResponse>{
		const res = await fetch(`/tags/${id}`);

		const json = await(res.json().then(json => json).catch(() => null));
		if(json === null){
			return{
				status: false,
				errCode: VenceError.VENCE_UNKNOWN_ERROR
			}
		}
		return json;
	}
	async tagExists(input: string): Promise<TagExistsResponse>{

		const res = await fetch(`/tags/exists?input=${input}`);

		const json = await(res.json().then(json => json).catch(() => null));
		if(json === null){
			return{
				status: false,
				errCode: VenceError.VENCE_UNKNOWN_ERROR
			}
		}

		return json;

	}

	async getUploadingVideos(): Promise<VideosServerResponse>{
		const res = await fetch('/videos?uploading');
		switch(res.status as 500 | 204 | 200){
			case 500:{
				const errJson = await (res.json().then(json => json as ErrorEvent).catch(() => null));
				if(errJson == null){
					if(this.errorCallback){this.errorCallback(VenceError.VENCE_UNKNOWN_ERROR)}
					return {};
				}
				const errCode = errJson.errCode;
				if(this.errorCallback){this.errorCallback(errCode)};
				return {};
			}
			case 200: {
				const json = await(res.json().then(json => json).catch(() => null));
				if(json === null){
					if(this.errorCallback){this.errorCallback(VenceError.VENCE_INVALID_OUTPUT)}
					return {};
				}
				return json;
			}
			case 204: {
				return {};
			}
		}
	}
	async getErrorVideos(): Promise<ErrorVideosResponse>{
		const res = await fetch('/videos?error');

		const json = await this.unwrapRes<ErrorVideosResponse>(res);
		if(json == null){return this.unknownError()}
		return json;
	}
	async setVideoDuration(id: VideoID, duration: number){
		const iid = Number(id);
		if(isNaN(iid)){
			return VenceError.VENCE_BAD_INPUT;
		}
		const putObj = {
			id: iid,
			duration: duration
		}
		const res = await fetch(
			'/videos/duration',
			{
				method: 'PUT',
				body: JSON.stringify(putObj)
			}
		);
		
		const json = await(res.json().then(json => json as UpdateVideoFieldGeneral).catch(() => null));
		if(json === null){
			return VenceError.VENCE_UNKNOWN_ERROR;
		}
		if(!json.status){
			return json.errCode
		}

		return VenceError.VENCE_OK;
	}
	async setVideoPreview(id: VideoID, preview: Blob){
		const iid = Number(id);
		if(isNaN(iid)){
			return VenceError.VENCE_BAD_INPUT;
		}

		const res = await fetch(
			`/videos/${iid}/preview`,
			{
				method: 'PUT',
				body: preview,
				headers: {
					'Content-Type': 'application/octet-stream'
				}
			}
		);

		const json = await(res.json().then(json => json as UpdateVideoFieldGeneral).catch(() => null));

		if(json === null){
			if(this.updateUploadCallback){
				this.updateUploadCallback();
			}
			return VenceError.VENCE_UNKNOWN_ERROR;
		}
		if(!json.status){
			if(this.updateUploadCallback){
				this.updateUploadCallback();
			}
			return json.errCode;
		}
		if(this.updateUploadCallback){
			this.updateUploadCallback();
		}
		return VenceError.VENCE_OK;

	}
	async getVideoRecord(id: VideoID): Promise<GetVideoResponse>{
		const res = await fetch(`/videos/${id}`);

		const json = await(res.json().then(json => json as GetVideoResponse).catch((err) => {
			console.error(err);
			return null;
		}));
		if(json == null){
			return {status: false, errCode: VenceError.VENCE_UNKNOWN_ERROR}
		}
		return json;
	}
	async setVideoMeta(videoMeta: VideoMeta): Promise<CommonStatusResponseCode>{
		const res = await fetch(`/videos/${videoMeta.video_id}/meta`, {
			method: 'POST',
			body: JSON.stringify({
				name: videoMeta.name,
				tags: videoMeta.tags,
				notes: videoMeta.notes
			})
		})

		const json = await this.unwrapRes<CommonStatusResponseCode>(res);
		if(json === null){
			if(this.updateUploadCallback){
				this.updateUploadCallback();
			}
			return this.unknownError();
		}
		if(this.updateUploadCallback){
			this.updateUploadCallback();
		}
		return json;
	}
	async getVideoNotes(videoId: VideoID): Promise<GetVideoNotesResponse>{
		const res = await fetch(`/videos/${videoId}/notes`);
		
		const json = await this.unwrapRes<GetVideoNotesResponse>(res);
		if(json === null){
			return this.unknownError();
		}

		return json;
	}
	async getVideoTags(videoID: VideoID): Promise<GetVideoTagsResponse>{
		const res = await fetch(`/videos/${videoID}/tags`);

		const json = await this.unwrapRes<GetVideoTagsResponse>(res);
		if(json === null){
			return this.unknownError();
		}
		return json;
	}
	async loadVideosFromURLs(doubleNullTerminatedUrls: string):Promise<VenceError>{
		return await this.ferret.downloadVideosFromUrls(doubleNullTerminatedUrls);
	}
	async loadVideosFromPaths(doubleNullTerminatedPaths: string): Promise<VenceError>{
		return await this.ferret.downloadVideosFromPaths(doubleNullTerminatedPaths);
	}

	async getNote(id: number | string): Promise<GetNoteResponse>{
		const res = await fetch(`/notes/${id}`);

		const json = await this.unwrapRes<GetNoteResponse>(res);
		if(json === null){return this.unknownError();}

		return json;
	}
	async createNote(text: string): Promise<CreateNoteResponse>{
		const res = await fetch(`/notes`, {
			method: 'POST',
			body: JSON.stringify({text})
		});

		const json = await this.unwrapRes<CreateNoteResponse>(res);
		if(json === null){
			return this.unknownError();
		}
		return json;
	}
	async editNote(text: string, id: number): Promise<CommonStatusResponseCode>{
		const res = await fetch(`/notes/${id}`,{
			method: 'PUT',
			body: JSON.stringify({text})
		});
		
		const json = await this.unwrapRes<CommonStatusResponseCode>(res);
		if(json === null){
			return this.unknownError();
		}
		return json;
	}
	async deleteNote(id: number | string): Promise<CommonStatusResponseCode>{
		const res = await fetch(`/notes/${id}`,{
			method: "DELETE"
		});

		const json = await this.unwrapRes<CommonStatusResponseCode>(res);
		if(json == null){return this.unknownError()}

		return json;
	}
	async batchDeleteNotes(ids: number[]): Promise<CommonStatusResponseCode>{
		const res = await fetch(`/notes`, {
			method: 'DELETE',
			body: JSON.stringify({ids: ids})
		})

		const json = await this.unwrapRes<CommonStatusResponseCode>(res);
		if(json === null){return this.unknownError()}

		return json;
	}

	async getIntegrationsInfo():Promise<GetIntegrationsInfoResponse>{
		const res = await fetch(`/integrations`);

		const json = await this.unwrapRes<GetIntegrationsInfoResponse>(res);

		if(json === null){
			return this.unknownError();
		}

		return json
	}
	async getAppVersion(): Promise<GetAppVersionResponse>{
		const res = await fetch('/version');

		const json = await this.unwrapRes<GetAppVersionResponse>(res);

		if(json === null){
			return this.unknownError();
		}

		return json;
	}

	//integrations
	async downloadFfmpeg(){
		await this.ferret.downloadFfmpeg();
	}
	async deleteFfmpeg(){
		await this.ferret.deleteFfmpeg();
	}
	async cancelFfmpeg(){
		console.log(1);
		await this.ferret.cancelFfmpeg();
	}
	async downloadYtdlp(){
		await this.ferret.downloadYtdlp();
	}
	async deleteYtdlp(){
		await this.ferret.deleteYtdlp();
	}
	async cancelYtdlp(){
		await this.ferret.cancelYtdlp();
	}

	//settings
	async getSettings(): Promise<GetSettingsResponse>{
		const res = await fetch('/settings');

		const json = await this.unwrapRes<GetSettingsResponse>(res);
		if(json === null){
			return this.unknownError();
		}

		return json;
	}
	async updateSettings(settings: Settings): Promise<CommonStatusResponseCode>{
		const res = await fetch('/settings', {
			method: 'PUT',
			body: JSON.stringify(settings)
		});

		const json = await this.unwrapRes<CommonStatusResponseCode>(res);
		if(json === null){
			return this.unknownError();
		}

		return json;
	}

	setErrorHandler(cb: ErrorHandlerCallback){
		this.errorCallback = cb;
	}
	openFileDialog(): Promise<string[]>{
		return this.ferret.openFileDialog();
	}
}