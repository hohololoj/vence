<script setup lang="ts">
import { composer } from "../composables/composer";

	interface IconButtonProps{
		hint: string;
	}
	const props = defineProps<IconButtonProps>();
	const emit = defineEmits(['click']);

	const hintManager = composer.hintManager;
	function handleMouseEnter(e: MouseEvent){
		hintManager.showHint(e.target as HTMLElement, props.hint)
	}
	function handleMouseLeave(){
		hintManager.hideHint();
	}
	function handleClick(){
		hintManager.hideHint();
		emit('click');
	}

</script>

<template>
	<button class="icon-button" @mouseenter="handleMouseEnter" @mouseleave="handleMouseLeave" @click="handleClick">
		<slot/>
	</button>
</template>

<style>
	.icon-button{
		width: 100%;
		height: 100%;
		display: flex;
		align-items: center;
		justify-content: center;
		background: none;
		border: none;
		color: var(--color-text-muted);
		border-radius: 6px;
		transition: background-color 0.25s ease,
					color 0.25s ease;
	}
	.icon-button svg{
		width: 15px;
		height: 15px;
	}
	.icon-button:hover{
		background: var(--color-bg-hover);
		color: inherit;
	}
</style>