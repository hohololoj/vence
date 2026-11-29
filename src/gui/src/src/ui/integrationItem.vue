<script setup lang="ts">
import { IntegrationStates } from "../composables/api";
import { composer } from "../composables/composer.ts";
import { INTEGRATION_STATUS_TEXT_RU } from "../composables/errorController";
import ActionButton from "./actionButton.vue";
import DangerButton from "./dangerButton.vue";
import ProgressBar from "./progressBar.vue";


	interface IntegrationProps{
		name: string;
		description: string;
		version?: string;
		state: IntegrationStates
	}

	const integrationsController = composer.integrationsController;
	const integrationsState = integrationsController.getIntegrationsState();

	const props = defineProps<IntegrationProps>();
	
	const emit = defineEmits(['download', 'cancel', 'delete']);
</script>

<template>
	<div class="integration-item">

		<div class="integration-item__header">
			<div class="integration-item__header__name">
				<p class="integration-item__header__name__text">{{ props.name }}</p>
				<p class="integration-item__header__name__version" v-if="props.version">{{ props.version }}</p>
			</div>
			<div class="integration-item__header__state" :class="{
				'integration-item__header__state_installed': props.state === IntegrationStates.INSTALLED,
				'integration-item__header__state_not-installed': props.state === IntegrationStates.NOT_INSTALLED,
				'integration-item__header__state_downloading': props.state === IntegrationStates.DOWNLOADING,
				'integration-item__header__state_error': props.state === IntegrationStates.ERROR,
			}">
				<div class="integration-item__header__state__status-circle"></div>
				<p class="integration-item__header__state__status-text">{{ INTEGRATION_STATUS_TEXT_RU[props.state] }}</p>
			</div>
		</div>

		<p class="integration-item__description">{{ props.description }}</p>

		<div class="integration-item__progress-bar-wrapper" v-if="props.state === IntegrationStates.DOWNLOADING">
			<ProgressBar
				status="process"
				:percents="integrationsState.currentPercents"
				status-text=""
				:c-start="integrationsState.currentLoaded"
				:c-end="integrationsState.currentTotal"
				c-points="MB"
				:speed="integrationsState.currentSpeed"
				speed-points=""
				:eta-sec="null"
			/>
		</div>

		<div class="integration-item__action-buttons">

			<div class="integration-item__button-download" v-if="props.state === IntegrationStates.NOT_INSTALLED">
				<ActionButton @click="emit('download')">Скачать</ActionButton>
			</div>

			<div class="integration-item__button-retry" v-if="props.state === IntegrationStates.ERROR">
				<ActionButton @click="emit('download')">Повторить</ActionButton>
			</div>

			<div class="integration-item__button-delete" v-if="props.state === IntegrationStates.INSTALLED">
				<DangerButton @click="emit('delete')">Удалить</DangerButton>
			</div>

			<div class="integration-item__button-cancel" v-if="props.state === IntegrationStates.DOWNLOADING">
				<DangerButton @click="emit('cancel')">Отмена</DangerButton>
			</div>

		</div>

	</div>
</template>

<style>
	.integration-item{
		width: 100%;
		padding: 18px;
		background: var(--color-bg-input);
		border: 1px solid var(--color-border);
		border-radius: 10px;
		margin-top: 10px;
	}
	.integration-item__header{
		width: 100%;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}
	.integration-item__header__name{
		display: flex;
		gap: 10px;
		align-items: end;
	}
	.integration-item__header__name__text{
		font-size: 14px;
		font-weight: 700;
		line-height: 19px;
		color: var(--color-text);
	}
	.integration-item__header__name__version{
		font-size: 11px;
		line-height: 15px;
		color: var(--color-text-dim);
	}
	.integration-item__header__state{
		display: flex;
		gap: 6px;
		align-items: center;
	}
	.integration-item__header__state__status-circle{
		width: 7px;
		height: 7px;
		border-radius: 50%;
	}
	.integration-item__header__state_installed .integration-item__header__state__status-circle{
		background: var(--color-green);
	}
	.integration-item__header__state_not-installed .integration-item__header__state__status-circle{
		background: var(--color-text-muted);
	}
	.integration-item__header__state_downloading .integration-item__header__state__status-circle{
		background: var(--color-orange);
	}
	.integration-item__header__state_error .integration-item__header__state__status-circle{
		background: var(--color-red);
	}
	.integration-item__header__state__status-text{
		font-size: 12px;
		line-height: 16px;
		color: var(--color-text-muted);
	}
	.integration-item__description{
		font-size: 12px;
		line-height: 18px;
		color: var(--color-text-muted);
		margin-top: 10px;
	}
	.integration-item__progress-bar-wrapper{
		width: 100%;
		margin-top: 30px;
	}
	.integration-item__action-buttons{
		display: flex;
		gap: 10px;
		margin-top: 10px;
	}
</style>