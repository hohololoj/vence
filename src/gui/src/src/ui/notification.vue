<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import { NotificationTypes, type Notification } from "../composables/notificationController";
import IconCheck from "../icons/icon-check.vue";
import IconExit from "../icons/icon-exit.vue";
import IconInfo from "../icons/icon-info.vue";
import IconProblem from "../icons/icon-problem.vue";
import IconWarn from "../icons/icon-warn.vue";
import NotificationActionButton from "./notificationActionButton.vue";
import NotificationCancelButton from "./notificationCancelButton.vue";

	
	interface NotificationProps{
		notification: Notification | undefined;
		index: number;
	}
	const props = defineProps<NotificationProps>();
	
	const notificationsController = composer.notificationController;

	function handleCancelClick(){
		notificationsController.deleteNotification(props.index);
	}
	function handleActionClick(){
		if(props.notification!.actions.action !== false){
			props.notification!.actions.action.cb();
		}
	}

</script>

<template>
	<div class="notification" :class="{
		'notification_error': props.notification.type == NotificationTypes.ERROR,
		'notification_ok': props.notification.type == NotificationTypes.OK,
		'notification_warn': props.notification.type == NotificationTypes.WARN,
		'notification_info': props.notification.type == NotificationTypes.INFO,
		'notification_attention': props.notification.type == NotificationTypes.ATTENTION,
	}" v-if="props.notification !== undefined">

		<div class="notification-inner">

			<!-- Иконки -->
				<div class="notification-icon-wrapper" v-if="props.notification.type === NotificationTypes.ERROR || props.notification.type === NotificationTypes.ATTENTION">
					<IconProblem/>
				</div>
				<div class="notification-icon-wrapper" v-if="props.notification.type === NotificationTypes.OK">
					<IconCheck/>
				</div>
				<div class="notification-icon-wrapper" v-if="props.notification.type === NotificationTypes.WARN">
					<IconWarn/>
				</div>
				<div class="notification-icon-wrapper" v-if="props.notification.type === NotificationTypes.INFO">
					<IconInfo/>
				</div>
			<!-- Иконки -->

			<!-- Блок -->
				<div class="notification__content">
					<h3 class="notification__content__title">{{ props.notification.title }}</h3>
					<p class="notification__content__message">{{ props.notification.message }}</p>
					<div class="notification__content__actions-container" v-if="props.notification.actions.action || props.notification.actions.cancel">
						<NotificationActionButton @click="handleActionClick" v-if="props.notification.actions.action">{{ props.notification.actions.action.text }}</NotificationActionButton>
						<NotificationCancelButton @click="handleCancelClick">{{ props.notification.actions.cancel }}</NotificationCancelButton>
					</div>
				</div>
			<!-- Блок -->

			<!-- Кнопка закрыть -->
				<button class="notification__close-button" @click="handleCancelClick"><IconExit/></button>
			<!-- Кнопка закрыть -->

		</div>

	</div>
</template>

<style>
	@keyframes toast-in {
		from { transform: translateY(100%) scale(0.5); }
		to   { transform: translateY(0)   scale(1); }
	}
	.notification{
		padding: 14px 14px 14px 12px;
		border: 1px solid var(--color-border);
		border-left: 3px solid;
		border-radius: 8px;
		animation-name: toast-in;
		animation-play-state: running;
		animation-fill-mode: forwards;
		animation-timing-function: ease;
		animation-duration: 0.25s;
	}
	.notification-inner{
		display: grid;
		grid-template: auto / 28px auto 24px;
		column-gap: 12px;
	}
	.notification-icon-wrapper{
		width: 100%;
		height: 28px;
		border-radius: 8px;
		padding: 6px;
	}
	.notification_error{
		border-left-color: var(--color-red);
	}
	.notification_ok{
		border-left-color: var(--color-green);
	}
	.notification_warn{
		border-left-color: var(--color-yellow);
	}
	.notification_info{
		border-left-color: var(--color-accent);
	}
	.notification_attention{
		border-left-color: var(--color-orange);
	}
	.notification_error .notification-icon-wrapper{
		background: var(--color-red-soft);
		color: var(--color-red);
	}
	.notification_ok .notification-icon-wrapper{
		background: var(--color-green-soft);
		color: var(--color-green);
	}
	.notification_warn .notification-icon-wrapper{
		background: var(--color-yellow-soft);
		color: var(--color-yellow);
	}
	.notification_info .notification-icon-wrapper{
		background: var(--color-accent-soft);
		color: var(--color-accent);
	}
	.notification_attention .notification-icon-wrapper{
		background: var(--color-orange-soft);
		color: var(--color-orange);
	}
	.notification__content{
		display: flex;
		flex-direction: column;
		width: fit-content;
		max-width: 276px;
	}
	.notification__content__title{
		font-size: 13.5px;
		font-weight: 600;
		color: var(--color-text);
		word-break: break-all;
	}
	.notification__content__message{
		font-size: 12.5px;
		color: var(--color-text-muted);
		word-break: break-all;
		margin-top: 4px;
	}

	.notification__close-button{
		background: none;
		border: none;
		outline: none;
		width: 100%;
		height: 24px;
		padding: 6px;
		border-radius: 6px;
		color: var(--color-text-dim);
		transition: background-color 0.25s ease,
					color 0.25s ease;
		display: flex;
		align-items: center;
		justify-content: center;
	}
	.notification__close-button:hover{
		background: var(--color-bg-hover);
		color: var(--color-text);
	}
	.notification__close-button svg{
		width: 12px;
		height: 12px;
	}
	.notification__content__actions-container{
		margin-top: 10px;
		display: flex;
		gap: 8px;
	}
</style>