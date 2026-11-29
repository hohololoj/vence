<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import IconExit from "../icons/icon-exit.vue";

const hintManager = composer.hintManager;

function handleHoverOn(e: MouseEvent){
	hintManager.showHint(e.target as HTMLElement, 'Проверка не пройдена. Проверьте правильность ввода');
}
function handleHoverOff(){
	hintManager.hideHint();
}

</script>

<template>
	<div class="loader-err" @mouseenter="handleHoverOn" @mouseleave="handleHoverOff">
		<IconExit/>
	</div>
</template>

<style>
	.loader-err{
		width: 40px;
		height: 40px;
		display: flex;
		align-items: center;
		justify-content: center;
		background: var(--color-red);
		color: var(--color-text);
		border-radius: 8px;
	}
</style>