<script setup lang="ts">
import { SortValues } from "../composables/api.ts";
import IconCalendar from "../icons/icon-calendar.vue";

interface SortDateButtonProps{
	active: boolean;
	value: SortValues;
}

const emit = defineEmits(['click']);
const props = defineProps<SortDateButtonProps>();

</script>

<template>
	<button class="sort-date-button" :class="props.active ? 'sort-date-button_active' : ''" @click="emit('click')"><IconCalendar/>По дате</button>
</template>

<style>
	.sort-date-button{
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
	.sort-date-button:hover{
		color: var(--color-text);
	}
	.sort-date-button_active{
		color: var(--color-accent) !important;
		background: var(--color-accent-soft-2);
		border-color: var(--color-accent-soft-2);
	}
</style>