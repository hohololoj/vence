<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import { Themes } from "../composables/settingsController.ts";
import IconBright from "../icons/icon-bright.vue";
import IconDark from "../icons/icon-dark.vue";

const settingsController = composer.settingsController;

const settingsState = settingsController.getSettingsState();

function handleSetBright(){
	settingsController.switchTheme(Themes.BRIGHT);
}
function handleSetDark(){
	settingsController.switchTheme(Themes.DARK);
}

</script>

<template>
	<div class="theme-switcher" :class="settingsState.theme === Themes.DARK ? 'theme-switcher_dark' : 'theme-switcher_bright'">
		<button class="theme-switcher__button theme-switcher__button__dark" @click="handleSetDark">
			<IconDark/>
			Тёмная
		</button>
		<button class="theme-switcher__button theme-switcher__button__bright" @click="handleSetBright">
			<IconBright/>
			Светлая
		</button>
		<div class="theme-switcher__sliding-bg"></div>
	</div>
</template>

<style>
	.theme-switcher{
		width: auto;
		height: 38px;
		display: flex;
		gap: 2px;
		padding: 3px;
		background: var(--color-bg-input);
		border: 1px solid var(--color-border);
		border-radius: 8px;
		position: relative;
	}
	.theme-switcher__button{
		width: 90px;
		height: 30px;
		display: flex;
		gap: 6px;
		align-items: center;
		font-size: 13px;
		font-weight: 500;
		color: var(--color-text-muted);
		background: none;
		border: none;
		outline: none;
		border-radius: 6px;
		padding: 6.5px 12px;
		transition: color 0.2s ease;
	}
	.theme-switcher__button:hover{
		background: var(--color-bg-hover);
	}
	.theme-switcher__sliding-bg{
		background: var(--color-accent-soft);
		width: 90px;
		height: 30px;
		border-radius: 6px;
		position: absolute;
		transition: left 0.2s ease,
					right 0.2s ease;
	}
	.theme-switcher_dark .theme-switcher__button__dark{
		color: var(--color-accent);
		background: none !important;
	}
	.theme-switcher_bright .theme-switcher__button__bright{
		color: var(--color-accent);
		background: none !important;
	}
	.theme-switcher_dark .theme-switcher__sliding-bg{
		left: 3px;
	}
	.theme-switcher_bright .theme-switcher__sliding-bg{
		left: calc(100% - 93px);
	}
</style>