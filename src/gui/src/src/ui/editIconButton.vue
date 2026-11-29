<script setup lang="ts">
import IconEdit from "../icons/icon-edit.vue";


</script>

<template>
	<button class="edit-icon-button">
		<IconEdit/>
	</button>
</template>

<style>
	.edit-icon-button{
		height: 100%;
		aspect-ratio: 1/1;
		display: flex;
		align-items: center;
		justify-content: center;
		border-radius: 4px;
		background: none;
		border: none;
		color: var(--color-text-muted);
		transition: color 0.25s ease;
		padding-top: 1px;
	}
	.edit-icon-button:hover{
		color: var(--color-accent);
	}
</style>