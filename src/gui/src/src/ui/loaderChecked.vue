<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import IconCheck from "../icons/icon-check.vue";

const hintManager = composer.hintManager;

function handleHoverOn(e: MouseEvent){
	hintManager.showHint(e.target as HTMLElement, 'Проверка пройдена');
}
function handleHoverOff(){
	hintManager.hideHint();
}

</script>

<template>
	<div class="loader-checked" @mouseenter="handleHoverOn", @mouseleave="handleHoverOff">
		<IconCheck/>
	</div>
</template>

<style>
	.loader-checked{
		width: 40px;
		height: 40px;
		display: flex;
		align-items: center;
		justify-content: center;
		background: var(--color-green);
		color: var(--color-text);
		border-radius: 8px;
	}
</style>