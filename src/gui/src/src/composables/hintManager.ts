import { reactive } from "vue";

const HINT_SHOW_DEBOUNCE_SECONDS = 0.5;

interface HintState{
	shown: boolean;
	text: string;
	shrinkWidth: boolean;
	shrinkHeight: boolean;
}

export class HintManager{
		
	private state: HintState;
	private bindElement: HTMLElement | null = null;
	private hintElement: HTMLElement | null = null;
	private timer: number | null = null;

	constructor(){
		this.state = reactive<HintState>({
			shown: false,
			text: '',
			shrinkWidth: false,
			shrinkHeight: false,
		});
	}

	bind(el: HTMLElement){
		this.hintElement = el;
	}
	
	private switchVisibility(){
		this.state.shown = !this.state.shown;
	}

	private track(){
		if(!this.bindElement){
			alert("Не предоставлен элемент для прилипания");
			return;
		}
		if(!this.hintElement){
			alert("Не предоставлен элемент подсказки");
			return;
		}
		const rect = this.bindElement.getBoundingClientRect();
		
		const docWidth = document.documentElement.clientWidth;
		const docHeight = document.documentElement.clientHeight;
		
		if(rect.x + 200 < docWidth){
			this.hintElement.style.right = ``;
			this.hintElement.style.left = `${rect.x}px`;
		}
		else if (rect.x - (200 - rect.width) > 0){
			this.hintElement.style.left = ``;
			this.hintElement.style.right = `${docWidth - (rect.x + rect.width)}px`;
		}
		else if(rect.x + 100 < docWidth && rect.x - 100 > 0){
			const centerX = rect.x + rect.width/2;
			this.hintElement.style.right = ``;
			this.hintElement.style.left = `${centerX - 100}px`;
		}
		else{
			this.state.shrinkWidth = true;
			const centerX = rect.x + rect.width/2;
			this.hintElement.style.left = `${centerX - 100}px`;
		}

		if(rect.y + 8 + rect.height + this.hintElement.clientHeight < docHeight){
			this.hintElement.style.top = `${rect.y + 8 + rect.height}px`;
		}
		else if(rect.y - 8 - this.hintElement.clientHeight > 0){
			this.hintElement.style.top = `${rect.y - 8 - this.hintElement.clientHeight}px`
		}
		else{
			this.state.shrinkHeight = true;
		}
	}

	showHint = (el: HTMLElement, text: string) => {
		this.bindElement = el;
		this.state.text = text;
		this.track();
		this.timer = setTimeout(() => {
			this.switchVisibility();
		}, HINT_SHOW_DEBOUNCE_SECONDS*1000);
	}
	
	hideHint(){
		this.bindElement = null;
		this.state.text = '';
		this.state.shown = false;
		clearTimeout(this.timer || 0);
		this.timer = null;
	}

	getHintState(): Readonly<HintState>{
		return this.state;
	}

}