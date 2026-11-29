<script setup lang="ts">

	interface SettingsGroupProps{
		title: string;
	}

	const props = defineProps<SettingsGroupProps>()

</script>

<template>
	<div class="settings-group">
		<div class="settings-group__header">
			{{ props.title }}
		</div>
		<slot/>
	</div>
</template>

<style>
	.settings-group{
		width: 100%;
		display: flex;
		flex-direction: column;
	}
	.settings-group__header{
		height: 28px;
		text-transform: uppercase;
		color: var(--color-text-dim);
		font-size: 11px;
		border-bottom: 1px solid var(--color-border);
	}
</style>