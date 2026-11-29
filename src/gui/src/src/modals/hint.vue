<script setup lang="ts">
import { onMounted, ref } from "vue";
import { composer } from "../composables/composer";

	const hintManager = composer.hintManager;
	const hintState = hintManager.getHintState();

	const hintRef = ref<HTMLElement | null>(null);
	
	onMounted(() => {
		hintManager.bind(hintRef.value!);
	})
</script>

<template>
	<div v-show="hintState.text && hintState.shown" ref="hintRef" class="hint" :class="{'hint_shrink-width': hintState.shrinkWidth}">
		<p class="hint__value">
			{{ hintState.text }}
		</p>
	</div>
</template>

<style>
	.hint{
		max-width: 200px;
		width: fit-content;
		padding: 8px;
		height: fit-content;
		background: rgba(0,0,0,0.5);
		backdrop-filter: blur(10px);
		position: absolute;
		z-index: 998;
		display: flex;
		border-radius: 8px;
	}
	.hint__value{
		color: var(--color-text);
		font-size: 14px;
		text-align: center;
	}
</style>