import { createApp } from 'vue'
import './style.css'
import App from './App.vue'
import { composer } from "./composables/composer.ts"
import ErrorScreen from "./ErrorScreen.vue"

if(await composer.init()){
	createApp(App).mount('#app');
}
else{
	createApp(ErrorScreen).mount('#app');
}