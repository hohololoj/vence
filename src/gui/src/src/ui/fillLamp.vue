<script setup lang="ts">
import { composer } from "../composables/composer";

	interface FillLampProps{
		passed: boolean;
		hint: string;
	}
	const props = defineProps<FillLampProps>();

	const emit = defineEmits(['click']);

	const hintManager = composer.hintManager;

	function handleMouseEnter(e: MouseEvent){
		hintManager.showHint(e.target as HTMLElement, props.hint);
	}
	function handleMouseLeave(){
		hintManager.hideHint();
	}
	function handleLampClick(){
		hintManager.hideHint();
		emit('click')
	}
</script>

<template>
	<div class="fill-lamp" :class="props.passed ? 'fill-lamp_passed' : 'fill-lamp_rejected'" @click="handleLampClick" @mouseenter="handleMouseEnter" @mouseleave="handleMouseLeave">
		<slot/>
	</div>
</template>

<style>
	.fill-lamp{
		width: 28px;
		height: 28px;
		display: flex;
		align-items: center;
		justify-content: center;
		cursor: pointer;
		border-radius: 6px;
		transition: background-color 0.25s ease;
	}
	.fill-lamp:hover{
		background: var(--color-bg-hover);
	}
	.fill-lamp_passed{
		color: var(--color-green);
	}
	.fill-lamp_rejected{
		color: var(--color-red);
	}
	.fill-lamp svg{
		height: 15px;
		width: 15px;
	}
</style>