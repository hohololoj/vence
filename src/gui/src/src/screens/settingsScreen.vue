<script setup lang="ts">
import { Integrations, IntegrationStates } from "../composables/api.ts";
import { composer } from "../composables/composer.ts";
import { DownloadQualityTextRU, type DownloadQuality } from "../composables/settingsController.ts";
import IconExport from "../icons/icon-export.vue";
import IconImport from "../icons/icon-import.vue";
import CancelButton from "../ui/cancelButton.vue";
import DangerButton from "../ui/dangerButton.vue";
import IntegrationItem from "../ui/integrationItem.vue";
import ScreenTitle from "../ui/screenTitle.vue";
import Select from "../ui/select.vue";
import SettingsGroup from "../ui/settingsGroup.vue";
import SettingsItem from "../ui/settingsItem.vue";
import ThemeSwitcher from "../ui/themeSwitcher.vue";
import ToggleButton from "../ui/toggleButton.vue";

	const settingsController = composer.settingsController;
	const settingsState = settingsController.getSettingsState();
	const globalState = composer.getGlobalState();
	
	const integrationsController = composer.integrationsController;
	const integrationsState = integrationsController.getIntegrationsState();

	const settingsActions = {
		handleSwitchAutoplay: () => {settingsController.switchAutoplay()},
		handleSetDownloadQuality: (q: DownloadQuality) => {settingsController.setMaxVideoResolution(q)}
	}

	function handleIntegrationAction(id: string, action: string){
		integrationsController.handleIntegrationAction(id, action);
	}

	function test(integration: Integrations){

	}

</script>

<template>
	<div class="settings-screen">

		<ScreenTitle>
			<div class="settings-screen__title-wrapper">
				Настройки
				<ThemeSwitcher/>
			</div>
		</ScreenTitle>

		<div class="settings-screen__inner">
			
			<SettingsGroup title="плеер">
				<SettingsItem name="Автовоспроизведение" description="Автоматически запускать видео при открытии">
					<ToggleButton :active="settingsState.autoplay" @click="settingsActions.handleSwitchAutoplay"/>
				</SettingsItem>
			</SettingsGroup>

			<SettingsGroup title="загрузки">
				<SettingsItem name="Качество по умолчанию" description="Какое качество запрашивать у источника при скачивании">

					<Select 
						:options="Object.keys(DownloadQualityTextRU).map((key) => {return {valueId: Number(key), value: DownloadQualityTextRU[key]}})"
						:selected="settingsState.maxVideoResolution"
						@select="(q: DownloadQuality) => {settingsActions.handleSetDownloadQuality(q)}"
					/>

				</SettingsItem>
			</SettingsGroup>

			<SettingsGroup title="интеграции">

				<IntegrationItem
					name="ffmpeg"
					description="Нужен для обработки видео и аудио: конвертация форматов, обрезка, извлечение аудиодорожки, изменение разрешения и другие операции с медиафайлами."
					:version="integrationsState[Integrations.INTEGRATION_FFMPEG].state === IntegrationStates.INSTALLED ? integrationsState[Integrations.INTEGRATION_FFMPEG].version : undefined"
					:state="integrationsState[Integrations.INTEGRATION_FFMPEG].state"
					@delete="() => {handleIntegrationAction('ffmpeg', 'delete')}"
					@download="() => {handleIntegrationAction('ffmpeg', 'download')}"
					@cancel="() => {handleIntegrationAction('ffmpeg', 'cancel')}"
				/>

				<IntegrationItem
					name="yt-dlp"
					description="Нужен для скачивания видео с YouTube и других видеоплатформ. Поддерживает множество сайтов и позволяет выбирать качество, формат и другие параметры загрузки."
					:version="integrationsState[Integrations.INTEGRATION_YTDLP].state === IntegrationStates.INSTALLED ? integrationsState[Integrations.INTEGRATION_YTDLP].version : undefined"
					:state="integrationsState[Integrations.INTEGRATION_YTDLP].state"
					@delete="() => {handleIntegrationAction('ytdlp', 'delete')}"
					@download="() => {handleIntegrationAction('ytdlp', 'download')}"
					@cancel="() => {handleIntegrationAction('ytdlp', 'cancel')}"
				/>

				<IntegrationItem
					name="whisper.cpp"
					description="Модель распознавания речи для автоматической генерации субтитров. Позволяет транскрибировать аудиодорожки видео в текст."
					:version="integrationsState[Integrations.INTEGRATION_WHISPER].state === IntegrationStates.INSTALLED ? integrationsState[Integrations.INTEGRATION_WHISPER].version : undefined"
					:state="integrationsState[Integrations.INTEGRATION_WHISPER].state"
					@delete="() => {handleIntegrationAction('whisper', 'delete')}"
					@download="() => {handleIntegrationAction('whisper', 'download')}"
					@cancel="() => {handleIntegrationAction('whisper', 'cancel')}"
				/>

			</SettingsGroup>

			<SettingsGroup title="данные">

				<SettingsItem name="Сделать полный дамп" description="Создать полную резервную копию данных всего приложения">
					<CancelButton>
						<div class="dump-button-wrapper">
							<IconExport/>
							Экспортировать
						</div>
					</CancelButton>
				</SettingsItem>

				<SettingsItem name="Импорт дампа" description="Восстановить данные из архива">
					<CancelButton>
						<div class="dump-button-wrapper">
							<IconImport/>
							Импортировать
						</div>
					</CancelButton>
				</SettingsItem>

			</SettingsGroup>

			<SettingsGroup title="сброс настроек">
				<SettingsItem name="Вернуть настройки по умолчанию" description="Вернуть все настройки к значениям по умолчанию. Данные не затрагиваются">
					<DangerButton>Сбросить</DangerButton>
				</SettingsItem>
			</SettingsGroup>

			<SettingsGroup title="о программе">
				<div class="settings-screen__program-info">
					<div class="settings-screen__program-info__item">
						<p class="settings-screen__program-info__item__title">Vence</p>
						<p class="settings-screen__program-info__item__version">v{{ globalState.appInfo.version }}</p>
					</div>
					<div class="settings-screen__program-info__item" v-if="integrationsState[Integrations.INTEGRATION_YTDLP].state === IntegrationStates.INSTALLED">
						<p class="settings-screen__program-info__item__title">yt-dlp</p>
						<p class="settings-screen__program-info__item__version">{{ integrationsState[Integrations.INTEGRATION_YTDLP].version }}</p>
					</div>
					<div class="settings-screen__program-info__item" v-if="integrationsState[Integrations.INTEGRATION_FFMPEG].state === IntegrationStates.INSTALLED">
						<p class="settings-screen__program-info__item__title">ffmpeg</p>
						<p class="settings-screen__program-info__item__version">{{ integrationsState[Integrations.INTEGRATION_FFMPEG].version }}</p>
					</div>
					<div class="settings-screen__program-info__item" v-if="integrationsState[Integrations.INTEGRATION_WHISPER].state === IntegrationStates.INSTALLED">
						<p class="settings-screen__program-info__item__title">whisper</p>
						<p class="settings-screen__program-info__item__version">{{ integrationsState[Integrations.INTEGRATION_WHISPER].version }}</p>
					</div>
				</div>
			</SettingsGroup>

		</div>
	</div>
</template>

<style>
	.settings-screen{
		width: 100%;
		height: 100%;
		padding: 32px;
		background: var(--color-bg);
		overflow: auto;
	}
	.settings-screen__title-wrapper{
		display: flex;
		justify-content: space-between;
		align-items: center;
	}
	.settings-screen__inner{
		display: flex;
		flex-direction: column;
		width: 720px;
		margin: 0 auto;
		margin-top: 32px;
		gap: 32px;
	}
	.dump-button-wrapper{
		display: flex;
		align-items: center;
		gap: 8px;
	}
	.settings-screen__program-info{
		width: 100%;
		display: flex;
		flex-direction: column;
		gap: 8px;
		padding-top: 14px;
	}
	.settings-screen__program-info__item{
		width: 100%;
		display: grid;
		grid-template: max-content / 90px 1fr;
		column-gap: 8px;
		align-items: end;
	}
	.settings-screen__program-info__item__title{
		font-size: 13px;
		color: var(--color-text-muted);
		line-height: 18px;
	}
	.settings-screen__program-info__item__version{
		font-size: 12px;
		font-family: 'IBM Plex Mono';
		line-height: 16px;
		color: var(--color-text);
	}
</style>