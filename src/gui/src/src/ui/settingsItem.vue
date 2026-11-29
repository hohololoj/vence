<script setup lang="ts">

	interface SettingsItemProps{
		name: string;
		description?: string;
	}

	const props = defineProps<SettingsItemProps>();
	
</script>

<template>
	<div class="settings-item">
		<div class="settings-item__text">
			<p class="settings-item__text__name">{{ props.name }}</p>
			<p class="settings-item__text__description" v-if="props.description">{{ props.description }}</p>
		</div>
		<slot/>
	</div>
</template>

<style>
	.settings-item{
		width: 100%;
		display: grid;
		grid-template: min-content / 1fr max-content;
		padding: 16px 0;
	}
	.settings-item__text{
		display: flex;
		flex-direction: column;
		gap: 4px;
	}
	.settings-item__text__name{
		font-size: 14px;
		font-weight: 500;
		line-height: 19px;
		color: var(--color-text);
	}
	.settings-item__text__description{
		font-size: 12px;
		line-height: 16.8px;
		color: var(--color-text-muted);
	}
</style>