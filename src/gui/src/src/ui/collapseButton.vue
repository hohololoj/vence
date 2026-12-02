<script setup lang="ts">
import IconArrow from "../icons/icon-arrow.vue";

interface CollapseButtonProps{
	active: boolean;
}
const props = defineProps<CollapseButtonProps>()

const emit = defineEmits(['click']);

</script>

<template>
	<button class="button-collapse" @click="emit('click')">
		<IconArrow :direction="props.active ? 'left' : 'right' "/>
	</button>
</template>

<style>
	.button-collapse{
		background: none;
		border: none;
		border-radius: 8px;
		padding: 6px;
		transition: background-color 0.25s ease;
		display: flex;
		align-items: center;
		justify-content: center;
	}
	.button-collapse:hover{
		background: var(--color-bg-hover);
	}
</style>