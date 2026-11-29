<script setup lang="ts">
import { ref, watch } from "vue";


	interface RangeProps{
		fillPercents: number;
		thumbLeftX: number;
	}
	const props = defineProps<RangeProps>();
	const emit = defineEmits<{
		clickOffset: [offsetPercents: number]
	}>();

	const lineRef = ref<HTMLElement>();
	const thumbLeft = ref();
	watch(props, () => {
		console.log('props.thumbLeftX update: ', props.thumbLeftX);
		thumbLeft.value = props.thumbLeftX;
	})

	function handleLineClick(e: MouseEvent){
		const rect = (e.currentTarget as HTMLElement).getBoundingClientRect();
		const offsetPercents = ((e.clientX - rect.x)/rect.width)*100;
		emit("clickOffset", offsetPercents);
	}

	function handleThumbMove(e: MouseEvent){
		const rect = lineRef.value?.getBoundingClientRect();
		if(!rect){return}
		const clientX = e.clientX;
		if(clientX < rect.x){
			emit("clickOffset", 0);
			thumbLeft.value = 0;
		}
		else if(clientX > (rect.x+rect.width)){
			emit("clickOffset", 100);
			thumbLeft.value = 100;
		}
		else{
			const offsetPercents = ((e.clientX - rect.x)/rect.width)*100;
			thumbLeft.value = offsetPercents;
			emit("clickOffset", offsetPercents);
		}
	}

	function onThumbActivate() {
		document.addEventListener('mousemove', handleThumbMove)
		document.addEventListener('mouseup', onThumbDeactivate, { once: true })
		window.addEventListener('blur', onThumbDeactivate, { once: true })
		document.addEventListener('visibilitychange', onVisibilityChange)
	}

	function onVisibilityChange() {
		if (document.hidden) onThumbDeactivate()
	}

	function onThumbDeactivate() {
		document.removeEventListener('mousemove', handleThumbMove)
		document.removeEventListener('mouseup', onThumbDeactivate)
		window.removeEventListener('blur', onThumbDeactivate)
		document.removeEventListener('visibilitychange', onVisibilityChange)
	}

</script>

<template>
	<div class="range">
		<div ref="lineRef" class="range__line-container" @click="handleLineClick">
			<div class="range__line-filled" :style="{width: `${props.fillPercents}%`}"></div>
			<div class="range__line-empty" :style="{width: `${100-props.fillPercents}%`}"></div>
		</div>
		<div class="range__thumb" @mousedown="onThumbActivate" :style="{left: `${thumbLeft}%`}"></div>
	</div>
</template>

<style>
	.range{
		width: 100%;
		height: auto;
		position: relative;
	}
	.range__line-container{
		width: 100%;
		height: 4px;
		border-radius: 3px;
		cursor: pointer;
		display: flex;
	}
	.range__line-filled{
		height: 100%;
		background: var(--color-accent);
		border-top-left-radius: 3px;
		border-bottom-left-radius: 3px;
	}
	.range__line-empty{
		height: 100%;
		background: var(--color-text);
		border-top-right-radius: 3px;
		border-bottom-right-radius: 3px;
	}
	.range__thumb{
		width: 14px;
		height: 14px;
		border-radius: 50%;
		background: var(--color-text);
		box-shadow: 1px;
		position: absolute;
		top: 50%;
		transform: translateY(-50%);
		cursor: pointer;
		user-select: none;
	}
</style>