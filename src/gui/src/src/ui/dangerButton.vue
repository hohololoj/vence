<script setup lang="ts">

	const emit = defineEmits(['click']);

</script>

<template>
	<button class="danger-button" @click="emit('click')"><slot/></button>
</template>

<style>
	.danger-button{
		padding: 9.5px 15px;
		background: var(--color-bg-input);
		color: var(--color-red);
		border: 1px solid var(--color-red);
		border-radius: 8px;
		font-size: 13px;
		font-weight: 500;
		line-height: 18px;
		transition: background-color 0.2s ease,
					color 0.2s ease;
	}
	.danger-button:hover{
		color: var(--color-text);
		background: var(--color-red);
	}
</style>