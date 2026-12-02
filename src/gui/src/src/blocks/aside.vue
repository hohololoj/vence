<script setup lang="ts">
import { computed } from "vue";
import { composer } from "../composables/composer";
import { ScreensList } from "../composables/uiController.ts";
import AsideMenuItem from "../elements/asideMenuItem.vue";
import IconDownload from "../icons/icon-download.vue";
import IconLibrary from "../icons/icon-library.vue";
import IconManager from "../icons/icon-manager.vue";
import IconSettings from "../icons/icon-settings.vue";
import IconTag from "../icons/icon-tag.vue";
import Logo from "../icons/logo.vue";
import CollapseButton from "../ui/collapseButton.vue";

	const uiController = composer.uiController;
	const settingsController = composer.settingsController;
	const uiState = uiController.getUIState();
	const settingsState = settingsController.getSettingsState();

	const globalState = composer.getGlobalState();

	function handleCollapse(){
		settingsController.switchAsideOpened();
	}
	function handleNavigate(screen: ScreensList){
		uiController.setActiveScreen(screen);
	}

	const sizeStr = computed(() => {
		const mb = globalState.appInfo.sizeMB
		return mb > 1024 ? (mb / 1024).toFixed(1) : `${mb}`
	})

	const sizePoints = computed(() => {
		return globalState.appInfo.sizeMB > 1024 ? 'ГБ' : 'МБ'
	})

</script>

<template>
	<div class="aside" :class="settingsState.asideOpened ? 'aside_opened' : 'aside_closed'">

		<div class="aside__header">
			<Logo v-if="settingsState.asideOpened"/>
			<CollapseButton @click="handleCollapse" :active="settingsState.asideOpened"/>
		</div>

		<div class="aside__menu">

			<AsideMenuItem @click="handleNavigate(ScreensList.LIBRARY)" :text="'Библиотека'" :active="uiState.currentActiveScreen === ScreensList.LIBRARY" :aside-opened="settingsState.asideOpened">
				<IconLibrary/>
			</AsideMenuItem>

			<AsideMenuItem @click="handleNavigate(ScreensList.LOADER)" :text="'Загрузки'" :active="
				uiState.currentActiveScreen === ScreensList.LOADER || uiState.currentActiveScreen === ScreensList.PREVIEW || uiState.currentActiveScreen === ScreensList.META_INFO"
			 	:aside-opened="settingsState.asideOpened"
			>
				<IconDownload/>
			</AsideMenuItem>

			<AsideMenuItem @click="handleNavigate(ScreensList.MANAGER)" :text="'Менеджер'" :active="uiState.currentActiveScreen === ScreensList.MANAGER" :aside-opened="settingsState.asideOpened">
				<IconManager/>
			</AsideMenuItem>

			<AsideMenuItem @click="handleNavigate(ScreensList.TAGS)" :text="'Теги'" :active="uiState.currentActiveScreen === ScreensList.TAGS" :aside-opened="settingsState.asideOpened">
				<IconTag/>
			</AsideMenuItem>

			<AsideMenuItem @click="handleNavigate(ScreensList.SETTINGS)" :text="'Настройки'" :active="uiState.currentActiveScreen === ScreensList.SETTINGS" :aside-opened="settingsState.asideOpened">
				<IconSettings/>
			</AsideMenuItem>

		</div>

		<div class="aside__total-info" v-if="settingsState.asideOpened">
			<span class="info-text"><span class="info-text__value">{{ globalState.appInfo.cVideos }}</span> видео · <span class="info-text__value">{{ sizeStr }}</span> {{ sizePoints }}</span>
			<span class="info-version">v{{ globalState.appInfo.version }}</span>
		</div>
	</div>
</template>

<style>
	.aside{
		height: 100%;
		background: var(--color-bg-elev);
		border-right: 1px solid var(--color-border);
		transition: width 0.25s ease;
		display: grid;
		grid-template: min-content 1fr min-content / 100%;
	}
	.aside_opened{
		width: 220px;
	}
	.aside_closed{
		width: 56px;
	}
	.aside__header{
		width: 100%;
		display: flex;
		align-items: center;
		justify-content: center;
		padding: 13.5px 16px;
		justify-content: space-between;
		border-bottom: 1px solid var(--color-border);
	}
	.aside__menu{
		width: 100%;
		display: flex;
		flex-direction: column;
		gap: 2px;
		padding-top: 12px;
	}
	.aside__total-info{
		width: 100%;
		padding: 12px 16px;
		display: flex;
		flex-direction: column;
		gap: 2px;
		border-top: 1px solid var(--color-border);
	}
	.info-text{
		font-size: 13px;
		color: var(--color-text-muted);
	}
	.info-text__value{
		font-size: 13px;
		font-weight: 500;
		color: var(--color-text);
	}
	.info-version{
		font-size: 11px;
		color: var(--color-text-dim);
	}
</style>