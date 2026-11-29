<script setup lang="ts">
import { onMounted, ref } from "vue";
import IconSearch from "../icons/icon-search.vue";
import CallFolderDialogButton from "./callFolderDialogButton.vue";
import { composer } from "../composables/composer.ts";
import LoaderChecked from "./loaderChecked.vue";
import { ValidationState } from "../composables/loaderController.ts";
import LoaderErr from "./loaderErr.vue";

const textarea = ref(null);
const loaderController = composer.loaderController;
const loaderState = loaderController.getLoaderState();

onMounted(() => {
	loaderController.useAsTextarea(textarea.value);
})

function handleOpenFileDialogClick(){
	loaderController.callNativeFileDialog();
}

</script>

<template>
	<div class="loader-screen__searchbar">
		<div class="loader-screen__input-wrapper">
			<textarea
				ref="textarea"
				rows="1"
				placeholder="Вставьте ссылки или пути к файлам"
				class="loader-screen__input"
				@keydown.enter="loaderController.enterPressHandler"
				@input="loaderController.inputHandler"
				@paste="loaderController.pasteHandler"
			/>
			<div class="loader-screen__icon-search-wrapper">
				<IconSearch/>
			</div>
		</div>
		<CallFolderDialogButton v-if="loaderState.validationState === ValidationState.EMPTY" @click="handleOpenFileDialogClick"/>
		<LoaderChecked v-if="loaderState.validationState === ValidationState.OK"/>
		<LoaderErr v-if="loaderState.validationState === ValidationState.ERR"/>
	</div>
</template>

<style>
	.loader-screen__searchbar{
		width: 100%;
		display: grid;
		grid-template: 100% / 1fr 40px;
		column-gap: 8px;
		height: fit-content;
		min-height: 40px;
	}
	.loader-screen__input-wrapper{
		width: 100%;
		height: fit-content;
		position: relative;
	}
	.loader-screen__icon-search-wrapper{
		position: absolute;
		color: var(--color-text-muted);
		width: 16px;
		height: 16px;
		top: 19px;
		right: 12px;
		transform: translateY(-50%);
	}
	.loader-screen__input{
		width: 100%;
		height: fit-content;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		padding: 10px 44px 10px 16px;
		background: var(--color-bg-elev);
		transition: border 0.25s ease;
		outline: none;
		caret-color: var(--color-text);
		color: var(--color-text);
		resize: none;
		line-height: 18px;
	}
	.loader-screen__input::placeholder{
		color: var(--color-text-muted);
	}
	.loader-screen__input:active{
		border-color: var(--color-border-soft);
	}
</style>