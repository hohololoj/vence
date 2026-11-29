import { reactive } from "vue";
import { VenceError } from "./api";

export interface VideoPlayerInitData{
	videoElement: HTMLVideoElement;
}
export interface VideoPlayerState{
	currentMS: number;
	currentS: number;
	currentM: number;
	currentH: number;
	totalS: number;
	totalM: number;
	totalH: number;
	fillPercents: number;
}

interface FrameResponseSuccess{
	status: true;
	blob: Blob;
	duration: number;
}
interface FrameResponseFail{
	status: false,
	errCode: VenceError
}
type FrameResponse = FrameResponseSuccess | FrameResponseFail;

const seekFrameMS = 0.050;
const previewWidth = 1280;
const previewHeight = 720;
const previewQuality = 0.85;

export const baseState = {
	currentMS: 0,
	currentS: 0,
	currentM: 0,
	currentH: 0,
	totalS: 0,
	totalM: 0,
	totalH: 0,
	fillPercents: 0,
}

export class VideoPlayer{

	private videoElement!: HTMLVideoElement;
	private duration: number = 0;
	private totalMS = 0;
	
	private state!: VideoPlayerState;

	constructor(){
		this.state = reactive<VideoPlayerState>(baseState)
	}

	private onTimeUpdate = () => {
		const currentTotalMS = Math.round(this.videoElement.currentTime * 1000);

		Object.assign(this.state, {
			currentMS: currentTotalMS % 1000,
			currentS: Math.floor(currentTotalMS / 1000) % 60,
			currentM: Math.floor(currentTotalMS / 60000) % 60,
			currentH: Math.floor(currentTotalMS / 3600000),
			fillPercents: (currentTotalMS / this.totalMS) * 100
		});
	}
	
	onSeekForward = () => {
		if(this.duration - this.videoElement.currentTime > 5){
			this.videoElement.currentTime = this.videoElement.currentTime + 5;
		}
		else{
			this.videoElement.currentTime = this.duration;
		}
	}
	onSeekBack= () => {
		if(this.videoElement.currentTime - 5 < 0){
			this.videoElement.currentTime = 0;
		}
		else{
			this.videoElement.currentTime -= 5;
		}
	}
	onSeekFrameBack = () => {
		if(this.videoElement.currentTime - seekFrameMS < 0){
			this.videoElement.currentTime = 0;
		}
		else{
			this.videoElement.currentTime -= seekFrameMS;
		}
	}
	onSeekFrameForward = () => {
		if(this.videoElement.currentTime + seekFrameMS < this.videoElement.duration){
			this.videoElement.currentTime += seekFrameMS
		}
		else{
			this.videoElement.currentTime = this.duration;
		}
	}

	private keyListener = (e: KeyboardEvent) => {
		switch(e.code){
			case "ArrowRight": {
				e.preventDefault();
				e.stopPropagation();
				this.videoElement.pause();
				this.onSeekForward();
				break;
			}
			case 'ArrowLeft': {
				e.preventDefault();
				e.stopPropagation();
				this.videoElement.pause();
				this.onSeekBack();
				break;
			}
			case 'Comma': {
				e.preventDefault();
				e.stopPropagation();
				this.videoElement.pause();
				this.onSeekFrameBack();
				break;
			}
			case 'Period': {
				e.preventDefault();
				e.stopPropagation();
				this.videoElement.pause();
				this.onSeekFrameForward();
				break;
			}
		}
	}

	private registerEvents = () =>{
		this.videoElement.addEventListener('timeupdate', this.onTimeUpdate);
		this.videoElement.addEventListener('loadedmetadata', () => {
			if(!this.duration){this.duration = this.videoElement.duration;}
			this.totalMS = this.duration*1000;
			const totalIntegerSeconds = Math.trunc(this.duration);
			this.state.totalS = totalIntegerSeconds % 60;
			this.state.totalM = Math.floor(totalIntegerSeconds / 60) % 60;
			this.state.totalH = Math.floor(totalIntegerSeconds / 3600);
		}, {once: true})
		document.addEventListener('keydown', this.keyListener);
	}
	private releaseEvents = () => {
		this.videoElement.removeEventListener('timeupdate', this.onTimeUpdate);
		document.removeEventListener('keydown', this.keyListener);
	}
	private resetState(){
		this.state = baseState;
		this.totalMS = 0;
		this.duration = 0;
	}

	private setCurrentTiming(timing: number){
		this.videoElement.currentTime = timing;
	}

	init(initData: VideoPlayerInitData): VenceError{
		this.videoElement = initData.videoElement;
		this.duration = this.videoElement.duration;

		this.setCurrentTiming(0);
		this.videoElement.pause();
		this.registerEvents();
		return VenceError.VENCE_OK;
	}

	release(){
		this.releaseEvents();
		this.resetState();
	}

	getVideoPlayerState(): Readonly<VideoPlayerState>{
		return this.state;
	}
	setTimingByRangePercents(percents: number){
		const setTiming = this.duration/100*percents;
		this.videoElement.currentTime = setTiming;
	}

	async getCurrentFrameAsBlob(): Promise<FrameResponse> {
		this.videoElement.pause();
		const videoWidth = this.videoElement.videoWidth;
		const videoHeight = this.videoElement.videoHeight;

		if (!videoWidth || !videoHeight) {
			return { status: false, errCode: VenceError.VENCE_NO_VIDEO_DIMENSIONS }
		}

		const canvas = document.createElement('canvas');
		canvas.width = previewWidth;
		canvas.height = previewHeight;
		const ctx = canvas.getContext('2d');
		if (!ctx) {
			return { status: false, errCode: VenceError.VENCE_NO_CANVAS_2D }
		}

		const scale = Math.max(previewWidth / videoWidth, previewHeight / videoHeight);

		const drawWidth = videoWidth * scale;
		const drawHeight = videoHeight * scale;

		const offsetX = (previewWidth - drawWidth) / 2;
		const offsetY = (previewHeight - drawHeight) / 2;

		ctx.drawImage(this.videoElement, offsetX, offsetY, drawWidth, drawHeight);

		const durationMS = Math.trunc(this.videoElement.duration * 1000);

		return new Promise<FrameResponse>((resolve) => {
			canvas.toBlob(
				(blob) => {
					if (!blob) {
						return resolve({ status: false, errCode: VenceError.VENCE_NO_BLOB })
					}
					else {
						return resolve({ status: true, blob: blob, duration: durationMS })
					}
				},
				'image/webp',
				previewQuality
			)
		})
	}
}