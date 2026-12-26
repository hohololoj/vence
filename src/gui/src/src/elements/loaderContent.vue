<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import LoaderContentItem from "../ui/loaderContentItem.vue";

const loaderController = composer.loaderController;
const loaderState = loaderController.getLoaderState();

</script>

<template>
	<div class="loader-content" v-if="Object.keys(loaderState.uploadVideos).length + Object.keys(loaderState.errorVideos).length > 0">
		<div class="loader-content__loadings">
			<LoaderContentItem v-for="(video, id) in loaderState.uploadVideos" :video="video" :id="id"/>
		</div>
		<div class="loader-content__errors" v-if="Object.keys(loaderState.errorVideos).length != 0">
			<h2 class="loader-content__errors__title">Ошибки</h2>
			<LoaderContentItem v-for="(video, id) in loaderState.errorVideos" :video="video" :id="id"/>
		</div>
	</div>
</template>

<style>
	.loader-content{
		width: 100%;
		height: auto;
		display: flex;
		flex-direction: column;
		background: var(--color-bg-elev);
		border: 1px solid var(--color-border);
		border-radius: 10px;
	}
	.loader-content__loadings{
		display: flex;
		flex-direction: column;
	}
	.loader-content__errors{
		display: flex;
		flex-direction: column;
	}
	.loader-content__errors__title{
		padding: 14px 0 5px 16px;
		font-size: 11px;
		text-transform: uppercase;
		line-height: 15px;
		color: var(--color-text-dim);
	}
	.loader-content__loadings .loader-content-item:first-child{
		border-top-left-radius: 10px;
		border-top-right-radius: 10px;
	}
	.loader-content__errors .loader-content-item:last-child{
		border-bottom-left-radius: 10px;
		border-bottom-right-radius: 10px;
	}
</style>