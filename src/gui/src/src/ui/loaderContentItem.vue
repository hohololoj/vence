<script setup lang="ts">
import { Origins, VideoStates, type Video, type VideoID } from "../composables/api.ts";
import { composer } from "../composables/composer.ts";
import type { LoaderVideo } from "../composables/loaderController.ts";
import IconDelete from "../icons/icon-delete.vue";
import IconEdit from "../icons/icon-edit.vue";
import IconEncrypt from "../icons/icon-encrypt.vue";
import IconExit from "../icons/icon-exit.vue";
import IconInfo from "../icons/icon-info.vue";
import IconNoImage from "../icons/icon-no-image.vue";
import IconRecode from "../icons/icon-recode.vue";
import IconRestart from "../icons/icon-restart.vue";
import EmptyPreview from "./emptyPreview.vue";
import FillLamp from "./fillLamp.vue";
import IconButton from "./iconButton.vue";
import ProgressBar from "./progressBar.vue";

	interface LoaderItemProps{
		video: Video & Partial<LoaderVideo>;
		id: VideoID;
	}
	const props = defineProps<LoaderItemProps>();
	
	const loaderController = composer.loaderController;
	
	function trunc(s: string, n: number){
		return s.length > (n-3) ? s.slice(0, n-3) + "..." : s;
	}

	function handleSelectPreviewClick(){
		loaderController.selectPreview(props.id);
	}
	function handleFillMetadataClick(){
		loaderController.setMeta(props.id);
	}
	function handleEncryptClick(){

	}
	function handleRecodeClick(){

	}

</script>

<template>
	<div class="loader-content-item">

		<div class="loader-content-item__preview-wrapper">
			<EmptyPreview v-if="!props.video.has_preview"/>
			<img class="loader-content-item__preview-image" :src="`/previews/${props.id}`" alt="No Preview" v-if="props.video.has_preview">
		</div>

		<p class="loader-content-item__video-name">{{ trunc(props.video.name, 128) }}</p>
		
		<div class="loader-content-item__fill-lamps">
			<FillLamp @click="handleSelectPreviewClick" :passed="props.video.has_preview" :hint="props.video.has_preview ? 'Превью выбрано' : 'Превью не выбрано'"><IconNoImage/></FillLamp>
			<FillLamp @click="handleFillMetadataClick" :passed="props.video.has_meta" :hint="props.video.has_meta ? 'Метаданные заполнены' : 'Метаданные не заполнены'"><IconInfo/></FillLamp>
			<FillLamp :passed="props.video.is_encrypted" :hint="props.video.is_encrypted ? 'Зашифровано' : 'Не зашифровано'"><IconEncrypt/></FillLamp>
			<FillLamp :passed="!props.video.recode_recommended" :hint="props.video.recode_recommended ? 'Рекомендуется перекодирование' : 'Перекодирование не требуется'"><IconRecode/></FillLamp>
		</div>

		<div class="progress-bar-wrapper">
			<ProgressBar 
				:status="loaderController.getProgressStatus(props.video)"
				:percents="props.video.progress_percents"
				:status-text="loaderController.getProgressStatusText(props.video)"
				:c-start="props.video.cStart"
				:c-end="props.video.cEnd"
				:c-points="props.video.countPoints"
				:speed="props.video.speed"
				:speed-points="props.video.speedPoints"
				:eta-sec="props.video.etaSec"
			/>
		</div>

		<div class="loader-content-item__actions-container">
			<div class="loader-content-item__actions-container__item actions-container__item-regular">
				<IconButton :hint="'Редактировать'"><IconEdit/></IconButton>
			</div>
			<div class="loader-content-item__actions-container__item actions-container__item-danger" v-if="props.video.state != VideoStates.DONE">
				<IconButton :hint="'Отменить загрузку'"><IconExit/></IconButton>
			</div>
			<!-- TODO: ошибка загрузки которая может быть исправлена повтором, отразить в VideoState или error_type -->
			<div class="loader-content-item__actions-container__item actions-container__item-regular" v-if="props.video.error && props.video.origin_type == Origins.URL">
				<IconButton :hint="'Загрузить заново'"><IconRestart/></IconButton>
			</div>
			<div class="loader-content-item__actions-container__item actions-container__item-danger" v-if="props.video.error">
				<IconButton :hint="'Удалить'"><IconDelete/></IconButton>
			</div>
		</div>
	</div>
</template>

<style>
	.loader-content-item{
		width: 100%;
		padding: 12px 16px 15px 16px;
		display: grid;
		grid-template: 100% / 64px auto min-content 360px min-content;
		column-gap: 16px;
		gap: 16px;
		border-bottom: 1px solid var(--color-border);
		align-items: center;
	}
	.loader-content-item__preview-wrapper{
		height: 33px;
		width: 100%;
	}
	.loader-content-item__preview-image{
		display: block;
		width: 100%;
		height: 100%;
		object-fit: cover;
		object-position: center;
		border-radius: 4px;
	}
	.loader-content-item__video-name{
		font-size: 13px;
		font-weight: 500;
		line-height: 18px;
		color: var(--color-text);
	}
	.progress-bar-wrapper{
		width: 100%;
	}
	.loader-content-item__actions-container{
		display: flex;
		gap: 4px;
		align-items: center;
		width: fit-content;
	}
	.loader-content-item__actions-container__item{
		width: 28px;
		height: 28px;
		display: flex;
	}
	.actions-container__item-regular{
		color: var(--color-text);
	}
	.actions-container__item-danger{
		color: var(--color-red);
	}
	.loader-content-item__fill-lamps{
		width: auto;
		display: flex;
		gap: 6px;
		align-items: center;
	}
</style>