<script setup lang="ts">
	const emit = defineEmits(['click']);
</script>

<template>
	<button class="action-button" @click="emit('click')">
		<slot/>
	</button>
</template>

<style>
	.action-button{
		padding: 9.5px 16px;
		color: var(--color-text);
		background: var(--color-accent);
		border-radius: 8px;
		border: none;
		font-size: 13px;
		font-weight: 600;
		transition: background-color 0.25s ease;
	}
	.action-button:hover{
		background: var(--color-accent-hover);
	}
</style>