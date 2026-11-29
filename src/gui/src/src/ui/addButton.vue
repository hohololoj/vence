<script setup lang="ts">
import IconPlus from "../icons/icon-plus.vue";

	const emit = defineEmits(['click']);

</script>

<template>
	<button class="add-button" @click="emit('click')">
		<IconPlus/>
		<slot/>
	</button>
</template>

<style>
	.add-button{
		border: 1px solid var(--color-border);
		display: flex;
		gap: 6px;
		align-items: center;
		outline: none;
		color: var(--color-text);
		background: var(--color-bg-input);
		padding: 7.5px;
		border-radius: 8px;
	}
	.add-button:hover{
		background: var(--color-bg-hover);
	}
</style>