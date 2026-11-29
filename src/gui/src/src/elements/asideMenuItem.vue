<script setup lang="ts">
	import { composer } from "../composables/composer";
	
	interface AsideMenuItemProps{
		text: string;
		active: boolean;
	}

	const uiController = composer.uiController;
	const uiState = uiController.getUIState();

	const props = defineProps<AsideMenuItemProps>();
	const emit = defineEmits(['click'])

</script>

<template>
	<div class="aside-menu-item" :class="{'aside-menu-item_active': props.active, 'aside-menu-item_collapsed': (uiState.asideOpened === false)}" @click="emit('click')">
		<div class="aside-menu-item__active-marker" :class="props.active && 'aside-menu-item__active-marker_shown'"></div>
		<div class="aside-menu-item__content">
			<div class="aside-menu-item__content__icon"><slot/></div>
			<div class="aside-menu-item__content__text" v-if="uiState.asideOpened">{{ props.text }}</div>
		</div>
	</div>
</template>

<style>
	.aside-menu-item{
		width: 100%;
		display: flex;
		align-items: center;
		gap: 5px;
		cursor: pointer;
		padding: 0 8px;
		position: relative;
	}
	.aside-menu-item:hover .aside-menu-item__content{
		background: var(--color-bg-hover);
		color: white;
	}
	.aside-menu-item_active:hover .aside-menu-item__content{
		background: var(--color-accent-soft);
	}
	.aside-menu-item_active .aside-menu-item__content{
		background: var(--color-accent-soft);
		color: white;
	}
	.aside-menu-item__active-marker{
		opacity: 0;
		width: 3px;
		height: 20px;
		background: var(--color-accent);
		border-top-right-radius: 3px;
		border-bottom-right-radius: 3px;
		position: absolute;
		left: 0;
	}
	.aside-menu-item__active-marker_shown{
		opacity: 1;
	}
	.aside-menu-item_collapsed .aside-menu-item__content{
		padding: 10px 9.5px !important;
	}
	.aside-menu-item__content{
		width: 100%;
		padding: 10px 12px;
		display: flex;
		align-items: center;
		gap: 12px;
		transition: background-color 0.25s ease;
		border-radius: 6px;
		color: var(--color-text-muted);
	}
	.aside-menu-item__content__icon{
		color: inherit;
	}
	.aside-menu-item__content__text{
		font-size: 14px;
		font-weight: 500;
		color: inherit;
	}
</style>