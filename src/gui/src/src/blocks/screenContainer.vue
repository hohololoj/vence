<script setup lang="ts">
	import { composer } from "../composables/composer.ts";
import { ScreensList } from "../composables/uiController";
import LibraryScreen from "../screens/libraryScreen.vue";
import LoaderScreen from "../screens/loaderScreen.vue";
import ManagerScreen from "../screens/managerScreen.vue";
import MetaInfoScreen from "../screens/metaInfoScreen.vue";
import PreviewScreen from "../screens/previewScreen.vue";
import SettingsScreen from "../screens/settingsScreen.vue";
import TagScreen from "../screens/tagScreen.vue";

	const uiController = composer.uiController;
	const uiState = uiController.getUIState();

</script>

<template>
	<div class="screen-container">
		<LibraryScreen v-if="uiState.currentActiveScreen === ScreensList.LIBRARY"/>
		<LoaderScreen v-if="uiState.currentActiveScreen === ScreensList.LOADER"/>
		<ManagerScreen v-if="uiState.currentActiveScreen === ScreensList.MANAGER"/>
		<TagScreen v-if="uiState.currentActiveScreen === ScreensList.TAGS"/>
		<SettingsScreen v-if="uiState.currentActiveScreen === ScreensList.SETTINGS"/>
		<PreviewScreen v-if="uiState.currentActiveScreen === ScreensList.PREVIEW"/>
		<MetaInfoScreen v-if="uiState.currentActiveScreen === ScreensList.META_INFO"/>
	</div>
</template>

<style>
	.screen-container{
		width: 100%;
		height: 100%;
	}
</style>