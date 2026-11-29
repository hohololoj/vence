<script setup lang="ts">

	const emit = defineEmits(['click']);

</script>

<template>
	<button class="notification-cancel-button" @click="emit('click')">
		<slot/>
	</button>
</template>

<style>
	.notification-cancel-button{
		outline: none;
		border: none;
		padding: 6px 12px;
		font-size: 12px;
		font-weight: 500;
		line-height: 1.2;
		color: var(--color-text-muted);
		transition: background-color 0.25s ease,
					color 0.25s ease;
		border-radius: 8px;
		height: fit-content;
		background: none;
		border: 1px solid var(--color-border);
	}
	.notification-cancel-button:hover{
		background: var(--color-bg-hover);
		color: var(--color-text);
	}
</style>