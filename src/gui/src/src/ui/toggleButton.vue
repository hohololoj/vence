<script setup lang="ts">

	interface ToggleButtonProps{
		active: boolean;
	}

	const props = defineProps<ToggleButtonProps>();
	const emit = defineEmits(['click']);

</script>

<template>
	<div class="toggle-button" :class="props.active ? 'toggle-button_active': ''" @click="emit('click')">
		<div class="toggle-button__circle"></div>
	</div>
</template>

<style>
	.toggle-button{
		width: 40px;
		height: 22px;
		border-radius: 20px;
		background: var(--color-bg-elev);
		cursor: pointer;
		position: relative;
		transition: background-color 0.2s ease;
	}
	.toggle-button__circle{
		width: 16px;
		height: 16px;
		border-radius: 16px;
		position: absolute;
		top: 50%;
		left: 3px;
		transform: translateY(-50%);
		transition: left 0.2s ease;
		background: #fff;
	}
	.toggle-button_active{
		background: var(--color-accent);
	}
	.toggle-button_active .toggle-button__circle{
		left: calc(100% - 19px);
	}
</style>