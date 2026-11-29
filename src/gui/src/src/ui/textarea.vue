<script setup lang="ts">
import { ref } from "vue";

	interface TextareaProps{
		maxHeight: number;
		minHeight: number;
		maxLength: number;
		disabled?: boolean;
		value?: string;
	}

	const textareaRef = ref<HTMLTextAreaElement>();

	defineExpose({
		get el() { return textareaRef.value; },
	});

	const props = defineProps<TextareaProps>();

	function resize(){
		textareaRef.value!.style.height = "auto";

		const contentHeight = textareaRef.value!.scrollHeight;
		const setHeight = Math.max(props.minHeight, Math.min(contentHeight, props.maxHeight));
		textareaRef.value!.style.height = `${setHeight}px`;
	}

	function handleInput(){
		resize();
	}

</script>

<template>
	<textarea :disabled="!!props.disabled" :value="props.value ?? ''" class="textarea" :class="!!props.disabled && 'textarea_disabled'" ref="textareaRef" @input="handleInput" :maxlength="props.maxLength" :style="{minHeight: `${props.minHeight}px`, maxHeight: `${props.maxHeight}px`}"></textarea>
</template>

<style>
	.textarea{
		width: 100%;
		height: fit-content;
		background: var(--color-bg-input);
		border: 1px solid var(--color-border);
		border-radius: 6px;
		outline: none;
		resize: none;
		padding: 11px 13px;
		color: var(--color-text);
		overflow-y: auto;
	}
	.textarea_disabled{
		background: var(--color-bg-elev);
		border: none;
	}
</style>