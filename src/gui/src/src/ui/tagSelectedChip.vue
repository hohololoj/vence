<script setup lang="ts">
	import IconExit from "../icons/icon-exit.vue";

	const emit = defineEmits(['remove']);

</script>

<template>
	<div class="tag-select-chip">
		<slot/>
		<div class="icon-exit-wrapper" @click="emit('remove')">
			<IconExit/>
		</div>
	</div>
</template>

<style>
	.tag-select-chip{
		width: auto;
		height: 26px;
		background: var(--color-bg-input);
		display: flex;
		gap: 6px;
		align-items: center;
		padding: 4px 10px;
		color: var(--color-text);
		font-size: 13px;
		border-radius: 6px;
	}
	.icon-exit-wrapper svg{
		width: 16px;
		height: 16px;
	}
	.icon-exit-wrapper:hover{
		width: fit-content;
		height: fit-content;
		cursor: pointer;
		color: var(--color-red);
	}
</style>