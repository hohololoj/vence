<script setup lang="ts">
import IconDownload from "../icons/icon-download.vue";


</script>

<template>
	<div class="drop-allowed" @drop="(e) => {e.preventDefault()}" @dragover="(e) => {e.preventDefault(); e.dataTransfer!.dropEffect = 'copy';}">
		<div class="drop-allowed__inner">
			<div class="drop-allowed__content">

				<div class="drop-allowed__download-icon">
					<IconDownload/>
				</div>

				<p class="drop-allowed__text">Сбросьте файлы сюда</p>
				<p class="drop-allowed__info">MP4 · можно несколько сразу</p>

			</div>
		</div>
	</div>
</template>

<style>
	.drop-allowed{
		width: 100%;
		height: 100%;
		background: rgba(0,0,0,0.5);
		backdrop-filter: blur(5px);
		padding: 32px;
	}
	.drop-allowed__inner{
		width: 100%;
		height: 100%;
		border: 2px dashed var(--color-accent);
		border-radius: 12px;
		display: flex;
		align-items: center;
		justify-content: center;
	}
	.drop-allowed__content{
		display: flex;
		flex-direction: column;
		align-items: center;
		gap: 14px;
	}
	.drop-allowed__download-icon{
		width: 72px;
		height: 72px;
		border-radius: 50%;
		background: var(--color-accent-soft);
		display: flex;
		align-items: center;
		justify-content: center;
		color: var(--color-accent);
	}
	.drop-allowed__download-icon>.icon-loader,.drop-allowed__download-icon svg{
		width: 32px !important;
		height: 32px !important;
	}
	.drop-allowed__text{
		font-size: 20px;
		font-weight: 700;
		color: var(--color-text);
		letter-spacing: -1%;
		line-height: 27px;
	}
	.drop-allowed__info{
		font-size: 13px;
		line-height: 18px;
		color: var(--color-text-muted);
	}
</style>