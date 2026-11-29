<script setup lang="ts">
import Aside from "./blocks/aside.vue";
import ModalsContainer from "./blocks/modalsContainer.vue";
import NotificationsContainer from "./blocks/notificationsContainer.vue";
import ScreenContainer from "./blocks/screenContainer.vue";
import Hint from "./modals/hint.vue";


</script>

<template>
	<div class="app">
		<Aside/>
		<ScreenContainer/>
		<ModalsContainer/>
		<Hint/>
		<NotificationsContainer/>
	</div>
</template>

<style>
	.app{
		width: 100%;
		height: 100vh;
		display: grid;
		grid-template: 100% / min-content 1fr;
	}
	.stub{
		width: 100%;
		height: 100%;
	}
</style>