<script setup lang="ts">
import { onMounted, onUnmounted } from "vue";
import ActionButton from "../ui/actionButton.vue";
import CancelButton from "../ui/cancelButton.vue";
import { composer } from "../composables/composer.ts";

const dialogController = composer.dialogController;

interface DialogBuilderProps{
	title: string;
	subtitle: string;
	actionText: string;
	cancelText: string;
}
const props = defineProps<DialogBuilderProps>();

function handleCancelClick(){
	dialogController.onCancel()
}
function handleActionClick(){
	dialogController.onAction()
}

const listenKeys: Record<string, 1> = {
	'Enter': 1,
	'Escape': 1
}

function handleKeyPress(e: KeyboardEvent) {
	if (listenKeys[e.key] === undefined) return;
	if (e.repeat) return;
	if (e.isComposing || e.key === 'Process') return;

	if(e.key === 'Enter'){
		handleActionClick();
	}
	else if(e.key === 'Escape'){
		handleCancelClick();
	}
	else{
		console.warn("Ты что-то забыл сделать (dialogBuilder)");
	}
}

onMounted(() => {
	document.addEventListener('keydown', handleKeyPress, {capture: true});
})
onUnmounted(() => {
	document.removeEventListener('keydown', handleKeyPress, {capture: true});
})

</script>

<template>
	<div class="dialog-builder">

		<div class="dialog-builder__icon-wrapper">
			<slot/>
		</div>

		<h3 class="dialog-builder__title">{{ props.title }}</h3>
		<p class="dialog-builder__subtitle">{{ props.subtitle }}</p>

		<div class="dialog-builder__control-panel">
			<CancelButton @click="handleCancelClick">{{ props.cancelText }}</CancelButton>
			<ActionButton @click="handleActionClick">{{ props.actionText }}</ActionButton>
		</div>

	</div>
</template>

<style>
	
	.dialog-builder{
		width: 380px;
		height: auto;
		display: flex;
		flex-direction: column;
		padding: 22px;
		background: var(--color-bg-elev);
		border-radius: 12px;
	}
	.dialog-builder__icon-wrapper{
		width: 44px;
		height: 44px;
		border-radius: 8px;
		background: var(--color-accent-soft);
		display: flex;
		align-items: center;
		justify-content: center;
		color: var(--color-accent);
	}
	.dialog-builder__title{
		font-weight: 700;
		color: var(--color-text);
		line-height: 22px;
		margin-top: 16px;
	}
	.dialog-builder__subtitle{
		max-width: 100%;
		font-size: 14px;
		color: var(--color-text-muted);
		line-height: 19.5px;
		margin-top: 6px;
	}
	.dialog-builder__control-panel{
		width: 100%;
		display: flex;
		justify-content: flex-end;
		gap: 8px;
		margin-top: 16px;
	}
</style>