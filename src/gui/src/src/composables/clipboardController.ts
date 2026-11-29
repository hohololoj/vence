import type { CommonStatusResponse } from "./composer";

export class ClipboardController{

	constructor(){

	}

	async copy(str: string): Promise<CommonStatusResponse>{
		try{
			await navigator.clipboard.writeText(str);
			return {status: true};
		}
		catch(err){
			return {status: false, message: err instanceof Error ? err.message : String(err)}
		}
	}

}