<script setup lang="ts">
import { computed } from "vue";

	interface ProgressbarProps{
		status: "process" | "done" | "error";
		percents?: number;
		statusText?: string;
		cStart?: number | null;
		cEnd?: number | null;
		cPoints?: string | null;
		speed?: number | string | null;
		speedPoints?: string | null;
		etaSec?: number | null;
	}
	const props = defineProps<ProgressbarProps>();
	
	const eta = computed(() => {
		if(props.etaSec === null || props.etaSec === 0){return null;}
		
		let minutes = Math.floor((props.etaSec || 0)/60);
		const seconds = (props.etaSec || 0)%60;
		let hours = 0;
		if(minutes > 60){
			hours = Math.floor(minutes/60);
			minutes = minutes%60;
		}

		const secStr = seconds > 9 ? `${seconds}` : `0${seconds}`;
		const minStr = minutes > 9 ? `${minutes}` : `0${minutes}`;
		const hoursStr = hours > 0 ?
							hours > 9 ? `${hours}:` : `0${hours}:`
							:
							'';
							
		return `${hoursStr}${minStr}:${secStr}`;
	})

</script>

<template>
	<div class="progress-bar" :class="{
		'progress-bar_process': props.status === 'process',
		'progress-bar_error': props.status === 'error',
		'progress-bar_done': props.status === 'done'
	}">
		<div class="progress-bar__info">
			<p class="progress-bar__info__status">{{ props.statusText }}</p>
			<div class="progress-bar__info__numbers" v-if="props.cStart && props.cEnd && props.cPoints">
				<p class="divider" v-if="props.statusText?.length != 0">·</p>
				<p class="progress-bar__info__numbers__start">{{ props.cStart }}</p>
				<p> / </p>
				<p class="progress-bar__info__numbers__end">{{ props.cEnd }}</p>
				<p class="progress-bar__info__numbers__points"> {{ props.cPoints }}</p>
			</div>
			<div class="progress-bar__info__speed" v-if="props.speed && props.speed !== 0">
				<p class="divider">·</p>
				<p class="progress-bar__info__speed__number">{{ props.speed }}</p>
				<p class="progress-bar__info__speed__points" v-if="props.speedPoints">{{ props.speedPoints }}</p>
			</div>
			<div class="progress-bar__info__eta" v-if="props.etaSec">
				<p class="divider">·</p>
				<p class="progress-bar__info__eta__number">{{ eta }}</p>
			</div>
		</div>
		<div class="progress-line" :style="{ clipPath: `inset(0 ${100 - (percents ? percents == 0 ? 100 : percents : 100)}% 0 0 round 8px)` }"></div>
	</div>
</template>

<style>
	.progress-bar{
		width: 100%;
		height: 3px;
		border-radius: 2px;
		position: relative;
		border-radius: 3px;
	}
	.progress-line{
		width: 100%;
		height: 100%;
		border-radius: 3px;
		transition: translate 0.25s ease;
		transform-origin: left center;
	}
	.progress-bar_process .progress-line{
		background: var(--color-accent);
	}
	.progress-bar_done .progress-line{
		background: var(--color-green);
	}
	.progress-bar_error .progress-line{
		background: var(--color-red);
	}
	.progress-bar__info{
		width: fit-content;
		height: auto;
		position: absolute;
		top: -21px;
		display: flex;
		gap: 4px;
		font-size: 12px;
		font-weight: 500;
		line-height: 16px;
		color: var(--color-text-muted);
	}
	.progress-bar_process  .progress-bar__info{
		color: var(--color-text-muted);
	}
	.progress-bar_done .progress-bar__info{
		color: var(--color-green);
	}
	.progress-bar_error .progress-bar__info{
		color: var(--color-red);
	}
	.progress-bar__info__numbers{
		display: flex;
		gap: 4px;
	}
	.progress-bar__info__speed{
		display: flex;
		gap: 4px;
	}
	.progress-bar__info__eta{
		display: flex;
		gap: 4px;
	}
</style>