<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import IconFolder from "../icons/icon-folder.vue";

const hintManager = composer.hintManager;

const emit = defineEmits(['click']);

function handleHoverOn(e: MouseEvent){
	hintManager.showHint(e.target as HTMLElement, 'Вызвать нативное диалоговое окно')
}
function handleHoverOff(){
	hintManager.hideHint();
}

</script>

<template>
	<button class="call-folder-dialog-button" @mouseenter="handleHoverOn" @mouseleave="handleHoverOff" @click="emit('click')">
		<IconFolder/>
	</button>
</template>

<style>
	.call-folder-dialog-button{
		width: 40px;
		height: 40px;
		display: flex;
		align-items: center;
		justify-content: center;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		background: var(--color-bg-elev);
		color: var(--color-text-muted);
	}
</style>