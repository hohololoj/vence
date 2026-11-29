<script setup lang="ts">
import LoaderContent from "../elements/loaderContent.vue";
import LoaderSearchbar from "../ui/loaderSearchbar.vue";
import ScreenTitle from "../ui/screenTitle.vue";

</script>

<template>
	<div class="loader-screen">
		<div class="loader-screen__header">
			<ScreenTitle>Загрузки</ScreenTitle>
		</div>
		<div class="loader-screen__searchbar-container">
			<LoaderSearchbar/>
		</div>
		<div class="loader-screen__content-wrapper">
			<LoaderContent/>
		</div>
	</div>
</template>

<style>
	.loader-screen{
		width: 100%;
		height: 100%;
		background: var(--color-bg);
		padding: 32px;
		overflow: auto;
	}
	.loader-screen__searchbar-container{
		margin-top: 20px;
		width: 100%;
		height: fit-content;
	}
	.loader-screen__content-wrapper{
		margin-top: 24px;
		width: 100%;
		height: fit-content;
	}
</style>