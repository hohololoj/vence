<script setup lang="ts">
import { onBeforeUnmount, onMounted, reactive, ref } from "vue";
import { composer } from "../composables/composer.ts";
import { ScreensList } from "../composables/uiController.ts";
import { baseState, VideoPlayer, type VideoPlayerInitData, type VideoPlayerState } from "../composables/videoPlayer.ts";
import IconCheck from "../icons/icon-check.vue";
import IconFrameBack from "../icons/icon-frame-back.vue";
import IconNoImage from "../icons/icon-no-image.vue";
import IconSeekBack from "../icons/icon-seek-back.vue";
import ActionButton from "../ui/actionButton.vue";
import CancelButton from "../ui/cancelButton.vue";
import Range from "../ui/range.vue";
import ScreenTitle from "../ui/screenTitle.vue";
import { VenceError } from "../composables/api.ts";

const loaderController = composer.loaderController;
const uiController = composer.uiController;
const videoPlayer = composer.videoPlayer;
const notificationController = composer.notificationController;
const errorController = composer.errorController;
const task = loaderController.getPreviewPickerTask();

const videoElementRef = ref<HTMLVideoElement>();
const videoPlayerState = ref<VideoPlayerState>(baseState)

function handleCancelOnErrClick(){
	uiController.setActiveScreen(ScreensList.LOADER);
}

const actions = {
	handleSeekBack: () => {videoPlayer.onSeekBack()},
	handleSeekFrameBack: () => {videoPlayer.onSeekFrameBack()},
	handleSeekForward: () => {videoPlayer.onSeekForward()},
	handleSeekFrameForward: () => {videoPlayer.onSeekFrameForward()}
}

function handleCancelClick(){
	if(!task){return}
	task.resolver({action: 'cancel'});
}
async function handleSavePreviewClick(){
	if(!task){return}
	const blob = await videoPlayer.getCurrentFrameAsBlob();
	if(!blob.status){
		const errRes = errorController.getErrText(blob.errCode);
		if(errRes.show){
			notificationController.showErrorNotification(errRes.text);
		}
		return;
	}
	task.resolver({action: 'select', preview: blob.blob, duration_ms: blob.duration});
}

function preparePlayerInitData(): VideoPlayerInitData{
	return{
		videoElement: videoElementRef.value!,
	}
}

onMounted(() => {
	const initData = preparePlayerInitData();
	const status = videoPlayer.init(initData);
	if(status != VenceError.VENCE_OK){
		const errRes = errorController.getErrText(status);
		if(errRes.show){
			notificationController.showErrorNotification(errRes.text);
		}
		return;
	}
	videoPlayerState.value = videoPlayer.getVideoPlayerState()
})
onBeforeUnmount(() => {
	videoPlayer.release();
})

function setTimingByRangeClick(percents: number){
	videoPlayer.setTimingByRangePercents(percents);
}

</script>

<template>
	<div class="preview-screen">

		<div class="preview-picker__title-container">
			<ScreenTitle>Выбор превью</ScreenTitle>
			<p class="preview-picker__subtitle">Перемотайте видео и выберите кадр для обложки</p>
		</div>

		<div class="preview-screen__video-wrapper" v-if="(task && task.id)">
			<video ref="videoElementRef" :src="`/videos/${task.id}/stream`" muted class="preview-screen__video" fetchpriority="high" importance="high"></video>
		</div>

		<div class="preview-screen__fallback-container" v-if="!task || !task.id">
			<div class="icon-preview-screen__fallback-icon"><IconNoImage/></div>
			<h1 class="preview-screen__fallback-text">Видео не найдено</h1>
			<CancelButton @click="handleCancelOnErrClick">Назад</CancelButton>
		</div>

		<div class="preview-screen__control-panel">

			<div class="preview-screen__range-wrapper">
				<Range :fill-percents="videoPlayerState.fillPercents" :thumb-left-x="videoPlayerState.fillPercents" @click-offset="setTimingByRangeClick"/>
			</div>

			<div class="preview-screen__control-buttons">

				<div class="preview-screen__control-buttons__seek">

					<button class="preview-screen__control-buttons__seek__button" @click="actions.handleSeekBack">
						<IconSeekBack />
					</button>
					<button class="preview-screen__control-buttons__seek__button" @click="actions.handleSeekFrameBack">
						<IconFrameBack />
					</button>

				</div>

				<div class="preview-screen__control-buttons__timer-container">
					<div class="preview-screen__control-buttons__timer">
						<div class="preview-screen__control-buttons__timer__time">
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.currentH > 9 ? videoPlayerState.currentH : `0${videoPlayerState.currentH}` }}</p>
							<p class="preview-screen__control-buttons__timer__main-points">:</p>
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.currentM > 9 ? videoPlayerState.currentM : `0${videoPlayerState.currentM}` }}</p>
							<p class="preview-screen__control-buttons__timer__main-points">:</p>
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.currentS > 9 ? videoPlayerState.currentS : `0${videoPlayerState.currentS}` }}</p>
							<p class="preview-screen__control-buttons__timer__ms">.{{ videoPlayerState.currentMS < 100 ? videoPlayerState.currentMS < 10 ? `00${videoPlayerState.currentMS}` : `0${videoPlayerState.currentMS}` : videoPlayerState.currentMS}}</p>
						</div>
						<p class="preview-screen__control-buttons__timer__divider">/</p>
						<div class="preview-screen__control-buttons__timer__time">
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.totalH > 9 ? videoPlayerState.totalH : `0${videoPlayerState.totalH}` }}</p>
							<p class="preview-screen__control-buttons__timer__main-points">:</p>
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.totalM > 9 ? videoPlayerState.totalM : `0${videoPlayerState.totalM}` }}</p>
							<p class="preview-screen__control-buttons__timer__main-points">:</p>
							<p class="preview-screen__control-buttons__timer__main-points">{{ videoPlayerState.totalS > 9 ? videoPlayerState.totalS : `0${videoPlayerState.totalS}` }}</p>
						</div>
					</div>
				</div>

				<div class="preview-screen__control-buttons__seek">

					<button class="preview-screen__control-buttons__seek__button preview-screen__control-buttons__seek__button_reversed" @click="actions.handleSeekFrameForward">
						<IconFrameBack />
					</button>
					<button class="preview-screen__control-buttons__seek__button preview-screen__control-buttons__seek__button_reversed" @click="actions.handleSeekForward">
						<IconSeekBack />
					</button>

				</div>

			</div>

			<div class="preview-screen__control-buttons__actions">
				<CancelButton @click="handleCancelClick">Отмена</CancelButton>
				<ActionButton @click="handleSavePreviewClick">
					<div class="preview-screen__control-buttons__actions__action-button-inner">
						<IconCheck/>
						Сохранить видео
					</div>
				</ActionButton>
			</div>

		</div>
	</div>
</template>

<style>
	.preview-screen{
		width: 100%;
		height: 100%;
		background: var(--color-bg);
		display: grid;
		grid-template: min-content 1fr min-content / 100%;
	}
	.preview-picker__title-container{
		padding: 20px 32px 16px 32px;
		display: flex;
		flex-direction: column;
		gap: 4px;
	}
	.preview-picker__subtitle{
		font-size: 13px;
		line-height: 18px;
		color: var(--color-text-muted);
	}
	.preview-screen__fallback-container{
		width: 100%;
		height: 500px;
		padding: 32px;
		display: flex;
		flex-direction: column;
		align-items: center;
		justify-content: center;
		color: var(--color-text);
		gap: 12px;
	}
	.icon-preview-screen__fallback-icon{
		width: 160px;
		height: 160px;
		display: flex;
	}
	.icon-preview-screen__fallback-icon svg{
		width: 100%;
		height: 100%;
	}
	.preview-screen__fallback-text{
		color: var(--color-text);
		text-align: center;
	}
	.preview-screen__video-wrapper{
		width: 100%;
		height: 100%;
		min-height: 0;
		background: var(--color-bg-player);
		display: flex;
		justify-content: center;
	}
	.preview-screen__video{
		max-width: 100%;
		max-height: 100%;
		height: auto;
		object-fit: contain;
	}
	.preview-screen__control-panel{
		width: 100%;
		display: flex;
		flex-direction: column;
		gap: 16px;
	}
	.preview-screen__range-wrapper{
		width: 100%;
		padding: 10px 32px;
	}
	.preview-screen__control-buttons{
		width: 100%;
		display: grid;
		grid-template: min-content / min-content 1fr min-content;
		padding: 0px 32px;
	}
	.preview-screen__control-buttons__seek{
		height: 36px;
		display: flex;
		gap: 6px;
	}
	.preview-screen__control-buttons__seek__button{
		width: 36px;
		height: 36px;
		background: var(--color-bg-input);
		display: flex;
		align-items: center;
		justify-content: center;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		color: var(--color-text);
		transition: background-color 0.25s ease;
	}
	.preview-screen__control-buttons__seek__button_reversed{
		transform: rotate(180deg);
	}
	.preview-screen__control-buttons__seek__button:hover{
		background: var(--color-bg-hover);
	}
	.preview-screen__control-buttons__timer-container{
		display: flex;
		justify-content: center;
		align-items: center;
		user-select: none;
	}
	.preview-screen__control-buttons__timer{
		padding: 6px 12px;
		background: var(--color-bg-input);
		border: 1px solid var(--color-border);
		border-radius: 8px;
		display: flex;
		gap: 4px;
	}
	.preview-screen__control-buttons__timer__time{
		display: flex;
		gap: 2px;
	}
	.preview-screen__control-buttons__timer__main-points{
		color: var(--color-text);
		font-size: 14px;
		font-weight: 500;
	}
	.preview-screen__control-buttons__timer__ms{
		font-size: 14px;
		font-weight: 500;
		color: var(--color-text-dim);
	}
	.preview-screen__control-buttons__timer__divider{
		font-size: 14px;
		font-weight: 500;
		color: var(--color-text-dim);
	}
	.preview-screen__control-buttons__actions{
		display: flex;
		justify-content: flex-end;
		padding: 16px 32px 24px 32px;
		gap: 10px;
		border-top: 1px solid var(--color-border);
	}
	.preview-screen__control-buttons__actions__action-button-inner{
		display: flex;
		gap: 8px;
		align-items: center;
	}
</style>