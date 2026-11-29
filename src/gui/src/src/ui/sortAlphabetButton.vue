<script setup lang="ts">
import { SortValues } from "../composables/api.ts";
import IconSort from "../icons/icon-sort.vue";

interface SortAlphabetButtonProps{
	active: boolean;
	value: SortValues;
}

const emit = defineEmits(['click']);
const props = defineProps<SortAlphabetButtonProps>();

</script>

<template>
	<button class="sort-alphabet-button" :class="props.active ? 'sort-alphabet-button_active' : ''" @click="emit('click')"><IconSort/>По алфавиту</button>
</template>

<style>
	.sort-alphabet-button{
		display: flex;
		gap: 6px;
		align-items: center;
		padding: 10.5px 14px;
		border: 1px solid var(--color-border);
		background: var(--color-bg-input);
		color: var(--color-text-muted);
		border-radius: 8px;
		font-size: 13px;
		transition: color 0.25s ease,
					background-color 0.25s ease,
					border-color 0.25s ease;
	}
	.sort-alphabet-button:hover{
		color: var(--color-text);
	}
	.sort-alphabet-button_active{
		color: var(--color-accent) !important;
		background: var(--color-accent-soft-2);
		border-color: var(--color-accent-soft-2);
	}
</style>