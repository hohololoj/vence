<script setup lang="ts">
import IconNoImage from "../icons/icon-no-image.vue";


</script>

<template>
	<div class="empty-preview">
		<IconNoImage/>
	</div>
</template>

<style>
	.empty-preview{
		width: 100%;
		height: 100%;
		display: flex;
		align-items: center;
		justify-content: center;
		background: #000;
		color: var(--color-text-dim);
		border-radius: 4px;
	}
</style>