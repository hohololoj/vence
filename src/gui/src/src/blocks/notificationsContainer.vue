<script setup lang="ts">
import { computed } from "vue";
import { composer } from "../composables/composer";
import Notification from "../ui/notification.vue";

	const notificationsController = composer.notificationController;
	const notificationsState = notificationsController.getNotificationsState();
	const active = computed(() => {
		return notificationsState.notifications.length !== 0;
	})

</script>

<template>
	<div class="notifications-container" v-if="active">
		<Notification v-for="idxOneBased in 4" :notification="notificationsState.notifications[idxOneBased-1]" :index="idxOneBased-1"/>
	</div>
</template>

<style>
	.notifications-container{
		width: fit-content;
		height: fit-content;
		position: fixed;
		right: 0;
		bottom: 0;
		display: flex;
		flex-direction: column-reverse;
		gap: 8px;
	}
</style>