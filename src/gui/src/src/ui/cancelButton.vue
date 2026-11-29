<script setup lang="ts">
	const emit = defineEmits(['click']);
</script>

<template>
	<button class="cancel-button" @click="emit('click')">
		<slot/>
	</button>
</template>

<style>
	.cancel-button{
		padding: 9.5px 16px;
		color: var(--color-text-muted);
		border: 1px solid var(--color-border);
		border-radius: 8px;
		background: none;
		transition: color 0.25s ease;
		font-size: 13px;
		font-weight: 600;
	}
	.cancel-button:hover{
		color: var(--color-text);
	}
</style>