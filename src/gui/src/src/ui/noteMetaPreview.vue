<script setup lang="ts">
import { computed, reactive, ref, watch } from "vue";
import type { Note, NoteID } from "../composables/api";
import { months } from "../composables/common";
import Textarea from "./textarea.vue";
import IconButton from "./iconButton.vue";
import IconEdit from "../icons/icon-edit.vue";
import IconDelete from "../icons/icon-delete.vue";
import CancelButton from "./cancelButton.vue";
import ActionButton from "./actionButton.vue";

	interface NotePreviewProps{
		note: {text: string, created_at: number};
		id: NoteID;
	}

	interface NotePreviewState{
		value: string;
		editing: boolean;
		prevValue: string;
	}
	
	const props = defineProps<NotePreviewProps>();
	const emit = defineEmits(['onDelete', 'onEdit']);
	const textareaRef = ref<InstanceType<typeof Textarea>>();

	const state = reactive<NotePreviewState>({
		value: props.note.text,
		editing: false,
		prevValue: '',
	})

	watch(() => props.note.text, () => {state.value = props.note.text});

	function handleEditClick(){
		state.editing = true;
		state.prevValue = textareaRef.value!.el!.value;
	}
	function handleCancelEditClick(){
		state.editing = false;
		state.value = state.prevValue;
	}
	function closeEditMode(){
		state.editing = false;
	}
	function handleSaveEditClick(){
		const value = textareaRef.value?.el?.value;
		emit('onEdit', value, props.id, closeEditMode);
	}

	const createdDate = computed(() => {
		const date = new Date(props.note.created_at);
		const day = date.getDate();
		const month = months[date.getMonth()].slice(0, 3);
		const year = date.getFullYear();

		const hoursN = date.getHours();
		const hoursFormat = hoursN > 9 ? hoursN : `0${hoursN}`;
		const minutesN = date.getMinutes();
		const minutesFormat = minutesN > 9 ? minutesN : `0${minutesN}`;

		return `${day} ${month} ${year}, ${hoursFormat}:${minutesFormat}`;
	})

</script>

<template>
	<div class="note-meta-preview">

		<div class="note-meta-preview__header">

			<p class="note-meta-preview__header__date">{{ createdDate }}</p>

			<div class="note-meta-preview__header__controls">

				<div class="note-meta-preview__header__controls__button-wrapper">
					<IconButton :hint="'Изменить'" @click="handleEditClick"><IconEdit/></IconButton>
				</div>

				<div class="note-meta-preview__header__controls__button-wrapper note-meta-preview__header__controls__button-wrapper__button-delete">
					<IconButton :hint="'Удалить'" @click="emit('onDelete')"><IconDelete/></IconButton>
				</div>

			</div>

		</div>

		<Textarea ref="textareaRef" :max-height="238" :min-height="20" :max-length="1024" :disabled="!state.editing" :value="state.value"/>

		<div class="note-meta-preview__edit-controls" v-if="state.editing">
			<CancelButton @click="handleCancelEditClick">Отмена</CancelButton>
			<ActionButton @click="handleSaveEditClick">Сохранить изменения</ActionButton>
		</div>

		
	</div>
</template>

<style>
	.note-meta-preview{
		width: 100%;
		display: flex;
		flex-direction: column;
		gap: 10px;
		background: var(--color-bg-elev);
		border: 1px solid var(--color-border);
		border-radius: 8px;
		padding: 11px 13px;
	}
	.note-meta-preview__header{
		width: 100%;
		display: flex;
		justify-content: space-between;
		align-items: center;
	}
	.note-meta-preview__header__date{
		font-size: 11px;
		color: var(--color-text-dim);
	}
	.note-meta-preview__header__controls{
		display: flex;
		gap: 2px;
	}
	.note-meta-preview__header__controls__button-wrapper{
		width: 22px;
		height: 22px;
	}
	.note-meta-preview__header__controls__button-wrapper:hover{
		color: var(--color-text);
	}
	.note-meta-preview__header__controls__button-wrapper__button-delete:hover{
		color: var(--color-red);
	}
	.note-meta-preview__edit-controls{
		width: 100%;
		display: flex;
		justify-content: flex-end;
		gap: 12px;
	}
</style>