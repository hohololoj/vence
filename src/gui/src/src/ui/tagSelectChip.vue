<script setup lang="ts">
	const emit = defineEmits(['click']);
</script>

<template>
	<div class="tag-select-chip" @click="emit('click')">
		<slot/>
	</div>
</template>

<style>
	.tag-select-chip{
		width: fit-content;
		height: 26px;
		background: var(--color-bg-input);
		display: flex;
		gap: 6px;
		align-items: center;
		padding: 4px 10px;
		color: var(--color-text);
		font-size: 13px;
		border-radius: 6px;
		cursor: pointer;
		transition: background-color 0.25s ease;
	}
	.tag-select-chip:hover{
		background: var(--color-bg-hover);
	}
</style>