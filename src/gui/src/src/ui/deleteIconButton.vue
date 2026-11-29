<script setup lang="ts">
import IconDelete from "../icons/icon-delete.vue";

const emit = defineEmits(['click']);

</script>

<template>
	<button class="delete-icon-button" @click="emit('click')">
		<IconDelete/>
	</button>
</template>

<style>
	.delete-icon-button{
		width: 100%;
		height: 100%;
		display: flex;
		align-items: center;
		justify-content: center;
		border-radius: 4px;
		background: none;
		border: none;
		color: var(--color-text-muted);
		transition: color 0.25s ease;
	}
	.delete-icon-button:hover{
		color: var(--color-red);
	}
</style>