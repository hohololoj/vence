<script setup lang="ts">

</script>

<template>
	<h1 class="screen-title">
		<slot/>
	</h1>
</template>

<style>
	.screen-title{
		font-size: 20px;
		line-height: 27px;
		font-weight: 700;
		color: var(--color-text);
	}
</style>