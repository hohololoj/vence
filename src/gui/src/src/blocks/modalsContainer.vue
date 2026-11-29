<script setup lang="ts">
import { composer } from "../composables/composer.ts";
import { ModalsList } from "../composables/uiController.ts";
import AddTag from "../modals/addTag.vue";
import DropAllowed from "../modals/dropAllowed.vue";

const uiController = composer.uiController;
const uiState = uiController.getUIState();

</script>

<template>
	<div class="modals-container" v-if="uiState.activeModal !== ModalsList.NOTHING">
		<DropAllowed v-if="uiState.activeModal === ModalsList.DRAG"/>
		<AddTag v-if="uiState.activeModal === ModalsList.ADD_TAG"/>
	</div>
</template>

<style>
	.modals-container{
		width: 100%;
		height: 100%;
		position: fixed;
		z-index: 999;
		display: flex;
		align-items: center;
		justify-content: center;
		background: rgba(0,0,0,0.5);
		backdrop-filter: blur(5px);
	}
</style>