<script setup lang="ts">
import { onMounted } from "vue";
import { composer } from "../composables/composer.ts";
import AddButton from "../ui/addButton.vue";
import ScreenTitle from "../ui/screenTitle.vue";
import SortAlphabetButton from "../ui/sortAlphabetButton.vue";
import SortDateButton from "../ui/sortDateButton.vue";
import { SortTypes } from "../composables/api.ts";
import TagGroup from "../elements/tagGroup.vue";
import { ModalsList } from "../composables/uiController.ts";
import { months } from "../composables/common.ts";


const uiController = composer.uiController;
const tagsController = composer.tagsController;
const tagsState = tagsController.getTagsState();

function handleSortAlphabetClick(){
	tagsController.sortAlphabet();
}
function handleSortDateClick(){
	tagsController.sortDate();
}
function handleAddTagClick(){
	uiController.showModal(ModalsList.ADD_TAG);
}
function handleSearch(){
	tagsController.updateTags();
}

onMounted(() => {
	tagsController.updateTags();
})

function processKey(key: string): string{
	if(tagsState.sortType == SortTypes.ALPHABET){return key}
	const date = new Date(key);

	let dayNum = date.getDate();
	const dayStr = dayNum > 9 ? `${dayNum}` : `0${dayNum}`;

	const monthNum = date.getMonth();
	const monthStr = months[monthNum];

	const yearStr = `${date.getFullYear()}`;
	
	return`${dayStr} ${monthStr} ${yearStr}`
}

</script>

<template>
	<div class="tag-screen">

		<div class="tag-screen__header">
			<div class="tag-screen__title-wrapper">
				<ScreenTitle>Теги</ScreenTitle>
				<p class="tag-screen__tags-counter">({{ tagsState.tagsCount }})</p>
			</div>
			<AddButton @click="handleAddTagClick">Новый тег</AddButton>
		</div>

		<div class="tag-screen__searchbar">

			<input type="text" @keydown.enter="handleSearch" class="tag-screen__searchbar__input" placeholder="Поиск по названию тега..." v-model="tagsState.searchStr">
			<SortAlphabetButton @click="handleSortAlphabetClick" :active="tagsState.sortType === SortTypes.ALPHABET" :value="tagsState.sortValue"/>
			<SortDateButton @click="handleSortDateClick" :active="tagsState.sortType === SortTypes.DATE" :value="tagsState.sortValue"/>
			
		</div>

		<div class="tag-screen__tags-container">
			<TagGroup v-for="tagsGroup in tagsState.tags" :title="processKey(tagsGroup.key)" :tags="tagsGroup.tags"/>
		</div>

	</div>
</template>

<style>
	.tag-screen{
		width: 100%;
		height: 100%;
		padding: 32px;
		background: var(--color-bg);
		display: flex;
		flex-direction: column;
	}
	.tag-screen__header{
		width: 100%;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}
	.tag-screen__title-wrapper{
		display: flex;
		gap: 4px;
		align-items: center;
	}
	.tag-screen__tags-counter{
		font-size: 20px;
		font-weight: 500;
		color: var(--color-text-dim);
		line-height: 27px;
	}
	.tag-screen__searchbar{
		width: 100%;
		display: grid;
		grid-template: 40px / 1fr auto auto;
		column-gap: 12px;
		margin-top: 20px;
	}
	.tag-screen__searchbar__input{
		width: 100%;
		height: 100%;
		border: 1px solid var(--color-border);
		border-radius: 8px;
		background: var(--color-bg-input);
		outline: none;
		padding: 0 16px;
		color: var(--color-text);
	}
	.tag-screen__searchbar__input::placeholder{
		color: var(--color-text-muted);
	}
	.tag-screen__tags-container{
		width: 100%;
		height: auto;
		display: flex;
		flex-direction: column;
		gap: 20px;
		margin-top: 24px;
	}
</style>