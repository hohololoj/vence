<script setup lang="ts">
import { onMounted, onUnmounted, reactive } from "vue";
import IconAddTag from "../icons/icon-add-tag.vue";
import ActionButton from "../ui/actionButton.vue";
import CancelButton from "../ui/cancelButton.vue";
import { composer } from "../composables/composer.ts";

const uiController = composer.uiController;
const tagsController = composer.tagsController

const inputValue = reactive<{value: string}>({value: ''});

function handleCancelClick(){
	uiController.hideModal();
}
async function handleAddClick(){
	tagsController.addTagFromModal(inputValue.value);
}

function handleKeyPress(e: KeyboardEvent) {
	if (e.key !== 'Enter') return;

	if (e.repeat) return;

	if (e.isComposing || e.keyCode === 229) return;

	handleAddClick()
}

onMounted(() => {
	document.addEventListener('keydown', handleKeyPress, {capture: true});
})
onUnmounted(() => {
	document.removeEventListener('keydown', handleKeyPress, {capture: true});
})

</script>

<template>
	<div class="add-tag">

		<div class="add-tag__icon-wrapper">
			<IconAddTag />
		</div>

		<h3 class="add-tag__title">Новый тег</h3>
		<p class="add-tag__subtitle">Введите название — тег появится в списке и будет доступен для видео</p>
		<input type="text" v-model="inputValue.value" class="add-tag__input" placeholder="Название тега...">

		<div class="add-tag__control-panel">
			<CancelButton @click="handleCancelClick">Отмена</CancelButton>
			<ActionButton @click="handleAddClick">Добавить</ActionButton>
		</div>

	</div>
</template>

<style>
	
	.add-tag{
		width: 380px;
		height: auto;
		display: flex;
		flex-direction: column;
		padding: 22px;
		background: var(--color-bg-elev);
		border-radius: 12px;
	}
	.add-tag__icon-wrapper{
		width: 44px;
		height: 44px;
		border-radius: 8px;
		background: var(--color-accent-soft);
		display: flex;
		align-items: center;
		justify-content: center;
		color: var(--color-accent);
	}
	.add-tag__title{
		font-weight: 700;
		color: var(--color-text);
		line-height: 22px;
		margin-top: 16px;
	}
	.add-tag__subtitle{
		max-width: 100%;
		font-size: 14px;
		color: var(--color-text-muted);
		line-height: 19.5px;
		margin-top: 6px;
	}
	.add-tag__input{
		height: 40px;
		width: 100%;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		background: var(--color-bg-input);
		outline: none;
		margin-top: 16px;
		font-size: 14px;
		transition: border-color 0.25s ease;
		color: var(--color-text);
		padding: 0px 14px;
	}
	.add-tag__input:focus{
		border-color: var(--color-border-soft);
	}
	.add-tag__control-panel{
		width: 100%;
		display: flex;
		justify-content: flex-end;
		gap: 8px;
		margin-top: 16px;
	}
</style>