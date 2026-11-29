<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import DeleteIconButton from "./deleteIconButton.vue";
import EditIconButton from "./editIconButton.vue";

	interface TagItemProps{
		tag: string;
		count?: number;
		id: number;
	}

	const tagsController = composer.tagsController;

	const props = defineProps<TagItemProps>();

	function handleDeleteClick(){
		tagsController.deleteTag(props.id);
	}
	function handleEditClick(){

	}

</script>

<template>
	<div class="tag-item">
		<p class="tag-item__value">{{ props.tag }}</p>
		<p class="tag-item__count" v-if="props.count">({{ props.count }})</p>
		<div class="tag-item__controls-container">
			<EditIconButton/>
			<DeleteIconButton @click="handleDeleteClick"/>
		</div>
	</div>
</template>

<style>
	.tag-item{
		display: flex;
		align-items: center;
		gap: 5px;
		width: fit-content;
		padding: 6px 12px;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		background: var(--color-bg-elev);
	}
	.tag-item:hover{
		background: var(--color-bg-hover);
	}
	.tag-item:hover .tag-item__controls-container{
		display: flex;
	}
	.tag-item__value{
		font-size: 13px;
		font-weight: 500;
		color: var(--color-text);
	}
	.tag-item__count{
		font-size: 12px;
		color: var(--color-text-dim);	
	}
	.tag-item__controls-container{
		display: none;
		align-items: center;
		gap: 8px;
	}
</style>