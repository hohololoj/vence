<script setup lang="ts">

	interface IconArrowProps{
		direction: "left" | "right";
	}

	const props = defineProps<IconArrowProps>()
</script>

<template>
	<div class="icon-arrow" :class="props.direction == 'left' ? 'icon-arrow_left' : 'icon-arrow_right'">
		<svg width="16" height="16" viewBox="0 0 16 16" fill="none" xmlns="http://www.w3.org/2000/svg"><path d="M10 12 6 8l4-4" stroke="#8a8a8a" stroke-width="1.333" stroke-linecap="round" stroke-linejoin="round"/></svg>
	</div>
</template>

<style>
	.icon-arrow{
		transition: transform 0.25s ease;
		display: flex;
	}
	.icon-arrow_right{
		transform: rotate(180deg);
	}
</style>