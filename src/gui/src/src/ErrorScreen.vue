<script setup lang="ts">
import { composer } from "./composables/composer";
import IconProblem from "./icons/icon-problem.vue";
import ActionButton from "./ui/actionButton.vue";
import CancelButton from "./ui/cancelButton.vue";

const errorString = composer.getInitError();
const clipboardController = composer.clipboardController;

async function handleCopyClick(){
	const actualError = composer.getInitError();
	const res = await clipboardController.copy(actualError);

	if(res.status){
		alert("Скопировано");
	}
	else{
		alert(res.message);
	}
}

</script>

<template>
	<div class="app-container">
		<div class="fatal">

			<div class="fatal__icon-container">
				<IconProblem/>
			</div>

			<h2 class="fatal__title">Не удалось запустить Vence</h2>

			<h3 class="fatal__subtitle">При инициализации произошла ошибка. Приложение не может продолжить работу.</h3>

			<div class="fatal__error-container">
				<h3 class="error-container__title">Текст ошибки</h3>
				<div class="error-container__error-message">
					<p class="error-message__content">{{ errorString }}</p>
				</div>
			</div>

			<div class="fatal__actions-container">
				<CancelButton @click="handleCopyClick">Скопировать ошибку</CancelButton>
				<ActionButton>Закрыть</ActionButton>
			</div>
		</div>
	</div>
</template>

<style>
	.app-container{
		width: 100%;
		height: 100vh;
		background: var(--color-bg);
		display: flex;
		align-items: center;
		justify-content: center;
	}
	.fatal{
		width: 520px;
		height: auto;
		display: flex;
		flex-direction: column;
		align-items: center;
		padding: 32px;
		background: var(--color-bg-elev);
		border-radius: 12px;
	}
	.fatal__icon-container{
		width: 56px;
		height: 56px;
		border-radius: 50%;
		background: var(--color-red-soft);
		color: var(--color-red);
		padding: 14px;
	}
	.fatal__title{
		font-size: 20px;
		color: var(--color-text);
		margin-top: 20px;
		font-weight: 600;
	}
	.fatal__subtitle{
		font-size: 13px;
		color: var(--color-text-muted);
		margin-top: 10px;
		text-align: center;
		line-height: 19.5px;
	}
	.fatal__error-container{
		width: 100%;
		height: fit-content;
		display: flex;
		flex-direction: column;
		padding: 14px 16px;
		background: var(--color-bg);
		border: 1px solid var(--color-border);
		border-radius: 12px;
		margin-top: 24px;
	}
	.error-container__title{
		font-size: 11px;
		color: var(--color-text-dim);
		text-transform: uppercase;
		letter-spacing: 0.6px;
	}
	.error-message__content{
		margin-top: 20px;
		width: 100%;
		height: auto;
		font-size: 12px;
		line-height: 19.2px;
		font-family: 'Consolas';
		color: var(--color-text);
		text-align: center;
	}
	.fatal__actions-container{
		width: 100%;
		display: flex;
		justify-content: center;
		gap: 10px;
		margin-top: 24px;
	}
</style>