<script setup lang="ts">
import { onBeforeUnmount, onMounted, reactive, ref } from "vue";
import IconEdit from "../icons/icon-edit.vue";
import IconNoImage from "../icons/icon-no-image.vue";
import ScreenTitle from "../ui/screenTitle.vue";
import { composer } from "../composables/composer";
import { VenceError, type Note, type NoteID, type Tag, type TagID } from "../composables/api.ts";
import TagSelectedChip from "../ui/tagSelectedChip.vue";
import TagSelectChip from "../ui/tagSelectChip.vue";
import Textarea from "../ui/textarea.vue";
import IconPlus from "../icons/icon-plus.vue";
import ActionButton from "../ui/actionButton.vue";
import NoteMetaPreview from "../ui/noteMetaPreview.vue";
import CancelButton from "../ui/cancelButton.vue";
import IconCheck from "../icons/icon-check.vue";
import { ScreensList } from "../composables/uiController.ts";

	interface MetaInfoState{
		name: string;
		has_preview: boolean;
		selectedTags: {[key: string]: string};
		tagSearchState: TagSearchState;
		tagInput: string;
		tagSearchResult: {[key: string]: Tag};
		addedNotes: {[key: NoteID]: {text: string, created_at: number}};
	}

	const enum TagSearchState{
		TAGS_FOUND = 1,
		TAGS_NOT_FOUND = 2,
		TAGS_EMPTY = 3,
	}

	const api = composer.api;
	const notificationController = composer.notificationController;
	const errorController = composer.errorController;
	const tagsController = composer.tagsController;
	const uiController = composer.uiController;
	const loaderController = composer.loaderController;
	const notesController = composer.notesController;
	let debounceTimer: number | null = null;

	const noteInputRef = ref<InstanceType<typeof Textarea>>();

	const state = reactive<MetaInfoState>({
		name: "",
		has_preview: false,
		selectedTags: {},
		tagSearchState: TagSearchState.TAGS_EMPTY,
		tagInput: '',
		tagSearchResult: {
			"1": {id: 1, tag: '123', created_at: 123}
		},
		addedNotes: {},
	})

	const id = loaderController.getMetaVideoId();

	onMounted(async () => {
		if(!id){
			notificationController.showErrorNotification('loaderController не предоставил id видео', 'Ошибка loaderController');
			uiController.setActiveScreen(ScreensList.LOADER);
			return;
		}
		const videoResponse = await api.getVideoRecord(id);
		if(!videoResponse.status){
			const err = errorController.getErrText(videoResponse.errCode);
			if(err.show){
				notificationController.showErrorNotification(err.text, "Не удалось получить запись видео");
			}
			return;
		}
		state.name = videoResponse.video.name;
		state.has_preview = videoResponse.video.has_preview;

		const notes = await notesController.getVideoNotes(id);
		state.addedNotes = notes;

		const tags = await tagsController.getVideoTags(id);
		const reformTags: Record<TagID, string> = {};
		for(const key in tags){
			reformTags[key as TagID] = tags[key].name;
		}
		state.selectedTags = reformTags;
	})

	async function clearNotes(){
		const ids_str = Object.keys(state.addedNotes);
		const ids_num = ids_str.map(id => Number(id));
		const response = await api.batchDeleteNotes(ids_num);
		if(!response.status){
			const errRes = errorController.getErrText(response.errCode);
			if(errRes.show){
				notificationController.showErrorNotification(errRes.text);
			}
		}
	}

	async function handleTagInput(){
		if(debounceTimer != null){
			clearTimeout(debounceTimer);
		}
		const str = state.tagInput;
		if(str.trim().length === 0){
			state.tagSearchState = TagSearchState.TAGS_EMPTY;
			state.tagSearchResult = {}
			return;
		}

		debounceTimer = setTimeout(async () => {
			const res = await api.searchTags(str);
			if (!res.status) {

				if (res.errCode === VenceError.VENCE_NOT_FOUND) {
					state.tagSearchState = TagSearchState.TAGS_NOT_FOUND;
					state.tagSearchResult = {}
					return;
				}

				const errRes = errorController.getErrText(res.errCode);
				if (errRes.show) {
					notificationController.showErrorNotification(errRes.text, "Не удалось получить список тегов");
				}
				state.tagSearchResult = {};
				state.tagSearchState = TagSearchState.TAGS_EMPTY
				return;
			}
			if (Object.keys(res.tags).length === 0) {
				state.tagSearchState = TagSearchState.TAGS_NOT_FOUND;
				state.tagSearchResult = {};
			}
			else {
				state.tagSearchState = TagSearchState.TAGS_FOUND;
				state.tagSearchResult = res.tags;
			}
		}, 200);
	}
	async function handleCreateNewTag(){
		const tag = state.tagInput;
		const exists = await api.tagExists(tag);

		if(!exists.status){
			const errRes = errorController.getErrText(exists.errCode);
			if(errRes.show){
				notificationController.showErrorNotification(errRes.text);
			}
			return;
		}
		if(exists.exists){return;}

		const result = await tagsController.addTagGeneral(tag);
		if(result){
			const tagInfo = await api.getSingleTag(`${result}`);
			if(!tagInfo.status){
				const errRes = errorController.getErrText(tagInfo.errCode);
				if(errRes.show){
					notificationController.showErrorNotification(errRes.text, 'Не удалось загрузить добавленный тег');
				}
				return;
			}
			state.selectedTags[`${result}`] = tagInfo.tag.tag;
			state.tagInput = '';
			state.tagSearchState = TagSearchState.TAGS_EMPTY;
			state.tagSearchResult = {};
		}
	}
	async function handleSelectTagClick(id: string){
		const selectedTag = state.tagSearchResult[id];
		if(!selectedTag){return}
		if(state.selectedTags[id] !== undefined){
			const errRes = errorController.getErrText(VenceError.VENCE_TAG_ALREADY_SELECTED);
			if(errRes.show){
				notificationController.showErrorNotification(errRes.text);
			}
			return;
		}
		state.selectedTags[id] = selectedTag.tag;
		state.tagInput = '';
		state.tagSearchState = TagSearchState.TAGS_EMPTY;
		state.tagSearchResult = {};
	}
	function handleRemoveSelectedTag(id: string){
		delete state.selectedTags[id];
	}

	async function handleAddNoteClick(){
		const rawNote = noteInputRef.value!.el!.value;

		const id = await notesController.addNote(rawNote);
		if(id === false){return;}

		const note = await notesController.getNote(id);
		if(note === false){return;}

		state.addedNotes[note.id] = {text: note.text, created_at: note.created_at};
		noteInputRef.value!.el!.value = '';
	}
	async function handleDeleteNoteClick(id: NoteID){
		const iid = Number(id);
		const res = await notesController.deleteNote(iid);

		if(!res){return;}

		delete state.addedNotes[id];
	}
	async function handleEditNote(text: string, id: number, closeEditCB: () => void) {

		const ok = await notesController.editNote(id, text);
		if(!ok){return;}

		const note = await notesController.getNote(id);
		if(note === false){return;}

		state.addedNotes[id].text = note.text;
		closeEditCB();
		
	}

	async function onMetaCancel(){
		if(Object.keys(state.addedNotes).length !== 0){
			await clearNotes();
		}
		uiController.setActiveScreen(ScreensList.LOADER);
	}
	async function onMetaSubmit(){
		const name = state.name.trim();
		if(name.length < 1 || name.length > 256){
			notificationController.showErrorNotification('Длина названия видео должна быть в пределах 1-256 символов');
			return;
		}
		const noteIds = Object.keys(state.addedNotes).map(id => Number(id));
		const status = await loaderController.updateMeta({
			video_id: id!,
			name: state.name,
			tags: Object.keys(state.selectedTags),
			notes: noteIds
		})

		if(status !== VenceError.VENCE_OK){
			const errRes = errorController.getErrText(status);
			if(errRes.show){
				notificationController.showErrorNotification(errRes.text, 'Не удалось сохранить мета информацию');
			}
			return;
		}

		state.addedNotes = {};
		uiController.setActiveScreen(ScreensList.LOADER);
	}

	onBeforeUnmount(() => {
		if(Object.keys(state.addedNotes).length !== 0){
			clearNotes();
		}
	})

</script>

<template>
	<div class="meta-info">
		<div class="meta-info__inner">

			<div class="meta-info__title-container">
				<ScreenTitle>Данные о видео</ScreenTitle>
				<p class="meta-info__subtitle">Эти данные помогут найти видео позже</p>
			</div>

			<div class="meta-info__preview-container">

				<div v-if="!state.has_preview" class="meta-info__preview-container__empty">
					<IconNoImage/>
				</div>

				<div class="meta-info__preview-container__select__text-container">
					<IconEdit/>
					<p class="meta-info__preview-container__select__text">Изменить превью</p>
				</div>

				<img v-if="state.has_preview && id" :src="`/previews/${id}`" class="meta-info__preview-container__image" alt="Превью отсутствует">

			</div>

			<div class="meta-info__input-container">
				<p class="meta-info__input-label">Название</p>
				<input type="text" class="meta-info__input" v-model="state.name">
			</div>
			
			<div class="meta-info__input-container meta-info__tag-container">

				<p class="meta-info__input-label">Теги</p>

				<div class="meta-info__selected-tags-container" v-if="Object.keys(state.selectedTags).length !== 0">
					<TagSelectedChip v-for="tag, id in state.selectedTags" @remove="() => {handleRemoveSelectedTag(id)}" :key="id">{{ tag }}</TagSelectedChip>
				</div>

				<input type="text" @input="handleTagInput" @keydown.enter="handleCreateNewTag" class="meta-info__input" :class="state.tagSearchState === TagSearchState.TAGS_EMPTY ? '' : 'meta-info__input_extended'" v-model="state.tagInput">

				<div class="meta-info__tag-search-result" v-if="state.tagSearchState != TagSearchState.TAGS_EMPTY">
					<TagSelectChip  v-if="state.tagSearchState === TagSearchState.TAGS_FOUND" v-for="tag, id in state.tagSearchResult" :key="id" @click="() => {handleSelectTagClick(id)}">{{ tag.tag }}</TagSelectChip>
					<p class="meta-info__tag-search-result__not-found-text" v-if="state.tagSearchState === TagSearchState.TAGS_NOT_FOUND">Теги не найдены.<br>Вы можете создать новый тег нажав Enter в строке поиска</p>
				</div>

			</div>

			<div class="meta-info__input-container meta-info__input-container__notes">
				<p class="meta-info__input-label">Заметки</p>
				<Textarea :min-height="76" :max-height="238" ref="noteInputRef" :max-length="1024"/>
				<ActionButton @click="handleAddNoteClick">
					<div class="add-note-button-content-wrapper">
						<IconPlus/>
						Добавить
					</div>
				</ActionButton>
				<div class="meta-info__input-container__notes__container">
					<NoteMetaPreview v-for="note, id in state.addedNotes" @on-delete="() => {handleDeleteNoteClick(id)}" @on-edit="handleEditNote" :note="note" :id="id"/>
				</div>
			</div>

			<div class="meta-info__controls">
				<CancelButton @click="onMetaCancel">Отмена</CancelButton>
				<ActionButton @click="onMetaSubmit">
					<div class="meta-info__controls__save-button-wrapper">
						<IconCheck/>
						Сохранить
					</div>
				</ActionButton>
			</div>

		</div>
	</div>
</template>

<style>
	.meta-info{
		width: 100%;
		height: 100%;
		background: var(--color-bg);
		overflow: auto;
	}
	.meta-info__inner{
		width: 656px;
		display: flex;
		flex-direction: column;
		margin: 0 auto;
		padding: 32px 0px;
	}
	.meta-info__title-container{
		display: flex;
		flex-direction: column;
		gap: 6px;
	}
	.meta-info__subtitle{
		font-size: 13px;
		color: var(--color-text-muted);
	}
	.meta-info__preview-container{
		width: 100%;
		height: auto;
		aspect-ratio: 16/9;
		border: 1px solid var(--color-border);
		margin-top: 24px;
		border-radius: 12px;
		cursor: pointer;
		position: relative;
		margin-bottom: 6px;
	}
	.meta-info__preview-container:hover .meta-info__preview-container__select__text-container{
		display: flex;
	}
	.meta-info__preview-container__empty{
		width: 100%;
		height: 100%;
		background: #000;
		border-radius: 12px;
		display: flex;
		align-items: center;
		justify-content: center;
		color: var(--color-text);
	}
	.meta-info__preview-container__empty .icon-no-preview, .meta-info__preview-container__empty svg{
		width: 60px;
		height: 60px;
	}
	.meta-info__preview-container__select__text-container{
		width: 100%;
		height: 100%;
		backdrop-filter: blur(10px);
		display: none;
		align-items: center;
		gap: 6px;
		color: var(--color-text);
		border: 1px solid var(--color-text);
		border-radius: 12px;
		justify-content: center;
		background: rgba(0, 0, 0, 0.75);
		position: absolute;
		left: 0;
		top: 0;
	}
	.meta-info__preview-container__image{
		width: 100%;
		height: 100%;
		object-fit: cover;
		object-position: center;
		border-radius: 12px;
	}
	.meta-info__input-container{
		display: flex;
		flex-direction: column;
		margin-top: 26px;
		gap: 8px;
	}
	.meta-info__tag-container{
		gap: 0;
	}
	.meta-info__tag-container .meta-info__input{
		margin-top: 8px;
	}
	.meta-info__input-label{
		font-size: 13px;
		font-weight: 500;
		color: var(--color-text);
	}
	.meta-info__input{
		width: 100%;
		height: 40px;
		background: var(--color-bg-input);
		border: 1px solid var(--color-border);
		border-radius: 8px;
		padding: 11px 13px;
		color: var(--color-text);
		outline: none;
	}
	.meta-info__input_extended{
		border-bottom-left-radius: 0;
		border-bottom-right-radius: 0;
	}
	.meta-info__selected-tags-container{
		width: 100%;
		display: flex;
		gap: 6px;
		row-gap: 5px;
		flex-wrap: wrap;
		height: auto;
		max-height: 150px;
		overflow: auto;
		margin-top: 8px;
	}
	.meta-info__tag-search-result{
		width: 100%;
		height: auto;
		max-height: 250px;
		background: var(--color-bg-input);
		border-bottom-left-radius: 6px;
		border-bottom-right-radius: 6px;
		border-left: 1px solid var(--color-border);
		border-right: 1px solid var(--color-border);
		border-bottom: 1px solid var(--color-border);
		overflow: auto;
		padding: 8px;
	}
	.meta-info__tag-search-result__not-found-text{
		color: var(--color-text-muted);
		font-size: 13px;
	}
	.meta-info__input-container__notes{
		align-items: flex-end;
	}
	.meta-info__input-container__notes .meta-info__input-label{
		align-self: start;
	}
	.add-note-button-content-wrapper{
		display: flex;
		gap: 6px;
		align-items: center;
		color: var(--color-text);
	}
	.meta-info__input-container__notes__container{
		width: 100%;
		display: flex;
		flex-direction: column;
		gap: 14px;
	}
	.meta-info__controls{
		margin-top: 40px;
		padding-top: 24px;
		border-top: 1px solid var(--color-border);
		display: flex;
		gap: 10px;
		justify-content: flex-end;
	}
	.meta-info__controls__save-button-wrapper{
		display: flex;
		gap: 6px;
		align-items: center;
	}
</style>