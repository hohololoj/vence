<script setup lang="ts">

	const emit = defineEmits(['click']);

</script>

<template>
	<button class="notification-action-button" @click="emit('click')">
		<slot/>
	</button>
</template>

<style>
	.notification-action-button{
		outline: none;
		border: none;
		padding: 6px 12px;
		font-size: 12px;
		font-weight: 500;
		line-height: 1.2;
		color: var(--color-text);
		transition: background-color 0.25s ease;
		border-radius: 8px;
		height: fit-content;
	}
	.notification_error .notification-action-button{
		background: var(--color-red-soft);
	}
	.notification_error .notification-action-button:hover{
		background: var(--color-red);
	}
	.notification_ok .notification-action-button{
		background: var(--color-green-soft);
	}
	.notification_ok .notification-action-button:hover{
		background: var(--color-green);
	}
	.notification_warn .notification-action-button{
		background: var(--color-yellow-soft);
	}
	.notification_warn .notification-action-button:hover{
		background: var(--color-yellow);
	}
	.notification_info .notification-action-button{
		background: var(--color-accent-soft);
	}
	.notification_info .notification-action-button:hover{
		background: var(--color-accent);
	}
	.notification_attention .notification-action-button{
		background: var(--color-orange-soft);
	}
	.notification_attention .notification-action-button:hover{
		background: var(--color-orange);
	}
</style>