<script setup lang="ts">
import type { Tag } from "../composables/api";
import TagItem from "../ui/tagItem.vue";


	interface TagGroupProps{
		title: string;
		tags: Tag[];
	}

	const props = defineProps<TagGroupProps>();

</script>

<template>
	<div class="tag-group">
		<p class="tag-group__title">{{ props.title }}</p>
		<div class="tag-group__list">
			<TagItem v-for="tag in props.tags" :tag="tag.tag" :count="1" :id="tag.id"/>
		</div>
	</div>
</template>

<style>
	.tag-group{
		width: 100%;
		height: 100%;
		display: flex;
		flex-direction: column;
		gap: 10px;
	}
	.tag-group__title{
		width: 100%;
		border-bottom: 1px solid var(--color-border);
		font-size: 12px;
		text-transform: uppercase;
		line-height: 16px;
		color: var(--color-text-dim);
		font-weight: 700;
	}
	.tag-group__list{
		width: 100%;
		height: auto;
		display: flex;
		flex-wrap: wrap;
		gap: 8px;
	}
</style>