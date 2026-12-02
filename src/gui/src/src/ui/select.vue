<script setup lang="ts">
import { reactive } from "vue";
import IconArrow from "../icons/icon-arrow.vue";


	interface Option{
		valueId: number;
		value: string;
	}
	export type OptionsList = Option[];

	interface SelectProps{
		options: OptionsList;
		selected: number | undefined;
	}
	interface SelectState{
		opened: boolean;
	}

	const props = defineProps<SelectProps>();
	const emit = defineEmits(['select']);
	
	const selectState = reactive<SelectState>({
		opened: false
	})
	
	function switchSelectOpened(){
		selectState.opened = !selectState.opened
	}
	function handleSelect(valueId: number){
		switchSelectOpened();
		emit('select', valueId);
	}

</script>

<template>
	<div class="select" :class="selectState.opened ? 'select_opened' : ''">
		<div class="select__inner">
			<div class="select__inner__current" @click="switchSelectOpened">
				<p class="select__text">{{ props.selected != undefined ? props.options.find(option => option.valueId === props.selected)?.value : 'Ничего не выбрано' }}</p>
				<div class="select__open-button-wrapper">
					<IconArrow direction="right"/>
				</div>
			</div>
			<div class="select__inner__list-wrapper">
				<div class="select__inner__list">
					<div class="select__inner__list__item" v-for="option in props.options" @click="() => {handleSelect(option.valueId)}">
						<p class="select__text">{{ option.value }}</p>
					</div>
				</div>
			</div>
		</div>
	</div>
</template>

<style>
	.select{
		width: auto;
		position: relative;
	}
	.select_opened .select__inner__current{
		border-bottom-left-radius: 0;
		border-bottom-right-radius: 0;
		border-bottom: none;
	}
	.select_opened .select__inner__list-wrapper{
		grid-template-rows: 1fr;
	}
	.select_opened .select__open-button-wrapper{
		transform: scaleY(-100%) rotate(90deg);
	}
	.select__inner{
		width: auto;
		max-width: 200px;
		height: fit-content;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		cursor: pointer;
	}
	.select__inner__current{
		height: 36px;
		width: auto;
		display: flex;
		gap: 23px;
		justify-content: space-between;
		padding: 9.5px 13px;
		background: var(--color-bg-input);
		border-radius: 8px;
		align-items: center;
	}
	.select__inner__current:hover{
		background: var(--color-bg-hover);
	}
	.select__text{
		font-size: 13px;
		color: var(--color-text);
		line-height: 18px;
		font-weight: 500;
	}
	.select__open-button-wrapper{
		width: 14px;
		height: 14px;
		display: flex;
		align-items: center;
		justify-content: center;
		transform: scaleY(100%) rotate(90deg);
		color: var(--color-text-muted);
		transition: transform 0.2s ease;
	}
	.select__inner__list-wrapper{
		display: grid;
		grid-template-columns: 1fr;
		grid-template-rows: 0fr;
		transition: grid-template-rows 0.2s ease;
	}
	.select__inner__list{
		border-bottom-left-radius: 8px;
		border-bottom-right-radius: 8px;
		display: flex;
		flex-direction: column;
		overflow: hidden;
	}
	.select__inner__list__item{
		padding: 9.5px 13px;
		cursor: pointer;
		background: var(--color-bg-input);
		color: var(--color-text);
		transition: background-color 0.2s ease;
	}
	.select__inner__list__item:hover{
		background: var(--color-bg-hover);
	}
	.select__inner__list__item:last-child{
		border-bottom-left-radius: 8px;
		border-bottom-right-radius: 8px;
	}
</style>