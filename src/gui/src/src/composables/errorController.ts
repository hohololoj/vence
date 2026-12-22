import { IntegrationStates, VenceError, VideoStates } from "./api";

export const MIN_NOTE_LENGTH = 1;
export const MAX_NOTE_LENGTH = 1024;

export const VENCE_ERROR_MESSAGES_RU: Record<VenceError, string> = {
	// general 0
	[VenceError.VENCE_OK]: 'Успешно',
	[VenceError.VENCE_NO_MEMORY]: 'Недостаточно памяти',
	[VenceError.VENCE_NO_SPACE]: 'Недостаточно места на диске',
	[VenceError.VENCE_BAD_INPUT]: 'Некорректные входные данные',
	[VenceError.VENCE_NOT_FOUND]: 'Не найдено',
	[VenceError.VENCE_UNKNOWN_ORIGIN]: 'Неизвестный источник файла',
	[VenceError.VENCE_NO_CWD]: 'Не удалось получить CWD',
	[VenceError.VENCE_ID_NOT_PRESENT]: 'Сервер не получил поле id',
	[VenceError.VENCE_ARCHIVE_CORRUPTED]: 'Скачанный архив поврежден и не может быть прочитан',
	[VenceError.VENCE_NO_YTDLP]: 'Установите yt-dlp в настройках для скачивания по ссылкам.',
	[VenceError.VENCE_SETTINGS_NOT_FOUND]: 'Не удалось получить запись настроек из БД',

	// file validation 1000
	[VenceError.VENCE_FILE_EXTENSION_NOT_FOUND]: 'У файла отсутствует расширение',
	[VenceError.VENCE_FILE_NAME_NOT_VALID]: 'Недопустимое имя файла',
	[VenceError.VENCE_FILE_NOT_VALID]: 'Файл повреждён или имеет неверный формат',
	[VenceError.VENCE_FILE_NOT_ACCESSIBLE]: 'Нет доступа к файлу',
	[VenceError.VENCE_FILE_BUSY]: 'Файл занят другим процессом',
	[VenceError.VENCE_COULDNT_CREATE_FILE]: 'Не удалось создать файл',
	[VenceError.VENCE_COULDNT_COPY_FILE]: 'Не удалось скопировать файл',
	[VenceError.VENCE_FILE_EXTENSION_TOO_LONG]: 'Слишком длинное расширение файла',
	[VenceError.VENCE_FILE_EMPTY]: 'Файл пуст',
	[VenceError.VENCE_FILE_NOT_FOUND]: 'Файл не найден',
	[VenceError.VENCE_COULDNT_DELETE_FOLDER]: 'Не удалось удалить папку',
	[VenceError.VENCE_COULDNT_CREATE_FOLDER]: 'Не удалось создать папку',

	[VenceError.VENCE_UNKNOWN_FILE_ERROR]: 'Неизвестная ошибка при работе с файлом',

	// db 2000
	[VenceError.VENCE_DB_BUSY]: 'База данных занята',
	[VenceError.VENCE_DB_CORRUPT]: 'База данных повреждена',
	[VenceError.VENCE_DB_READ_ONLY]: 'База данных доступна только для чтения',
	[VenceError.VENCE_DB_CONSTRAINT]: 'Нарушение ограничения базы данных',
	[VenceError.VENCE_DB_NOT_UNIQUE]: 'Нарушена уникальность записи',
	[VenceError.VENCE_DB_UNEXPECTED_NULL]: 'Неожиданное NULL-значение бд',
	[VenceError.VENCE_DB_BAD_INPUT]: 'Некорректные входные данные для базы данных',
	[VenceError.VENCE_DB_MISUSE]: 'Некорректное использование API базы данных',
	[VenceError.VENCE_DB_NO_FOREIGN_KEY]: 'Использован несуществующий внешний ключ',
	[VenceError.VENCE_DB_TAG_NOT_EXISTS]: 'Тег не существует',
	[VenceError.VENCE_DB_NOTE_NOT_EXISTS]: 'Заметка не существует',

	[VenceError.VENCE_DB_GENERAL_ERROR]: 'Общая ошибка базы данных',

	// ui 3000
	[VenceError.VENCE_UNKNOWN_ERROR]: 'Неизвестная ошибка',
	[VenceError.VENCE_INVALID_OUTPUT]: 'Недопустимый формат вывода',
	[VenceError.VENCE_NO_VIDEO_DIMENSIONS]: 'Не удалось получить размеры видео',
	[VenceError.VENCE_NO_CANVAS_2D]: 'Не удалось получить 2д контекст канваса',
	[VenceError.VENCE_NO_BLOB]: 'Не удалось получить BLOB превью',
	[VenceError.VENCE_TAG_ALREADY_SELECTED]: 'Тег уже выбран',
	[VenceError.VENCE_VIDEO_NAME_EMPTY]: 'Название видео не введено',
	[VenceError.VENCE_NOTE_TOO_SHORT]: `Минимальная длина заметки ${MIN_NOTE_LENGTH} символов`,
	[VenceError.VENCE_NOTE_TOO_LONG]: `Максимальная длина заметки ${MAX_NOTE_LENGTH} символов`,

	// http 4000
	[VenceError.VENCE_HTTP_INVALID_PARAMETER]: "Ошибка конфигурации сетевого подключения",
	[VenceError.VENCE_HTTP_INTERNAL_ERROR]: "Системный сбой сетевой службы. Перезапустите приложение или проверьте VPN и антивирус",
	[VenceError.VENCE_HTTP_INIT_FAILED]: "Не удалось подготовить сетевое подключение",
	[VenceError.VENCE_HTTP_CONNECTION_FAILED]: "Не удалось подключиться к серверу. Проверьте подключение к интернету или настройки VPN/прокси",
	[VenceError.VENCE_HTTP_TIMEOUT]: "Превышено время ожидания ответа от сервера.",
	[VenceError.VENCE_HTTP_SSL_ERROR]: "Ошибка защищенного соединения (SSL). Проверьте правильность системной даты и времени на компьютере",
	[VenceError.VENCE_HTTP_REDIRECT_FAILED]: "Ошибка перенаправления запроса",
	[VenceError.VENCE_HTTP_INVALID_RESPONSE]: "Получен некорректный ответ от сервера. Повторите попытку позже",
	[VenceError.VENCE_HTTP_ACCESS_DENIED]: "Доступ к ресурсу запрещен удаленным сервером (ошибка авторизации)",
	[VenceError.VENCE_HTTP_NOT_FOUND]: "Запрашиваемый файл или ресурс не найден на удаленном сервере",
	[VenceError.VENCE_HTTP_TOO_MANY_REQUESTS]: "Слишком много запросов к удаленному серверу. Подождите немного и повторите попытку",
	[VenceError.VENCE_HTTP_FOREIGN_SERVER_ERROR]: "Внутренняя ошибка удаленного сервера. Повторите попытку позже",
	[VenceError.VENCE_HTTP_REQUEST_REJECTED]: "Удаленный сервер отклонил запрос",


	// fatal
	[VenceError.VENCE_UNKNOWN]: 'Неизвестная ошибка',
	[VenceError.VENCE_FATAL]: 'Критическая ошибка',
};

export const VENCE_STATUS_TEXT_RU: Record<VideoStates, string> = {
	[VideoStates.EMPTY]: "Неизвестное состояние",
	[VideoStates.PRELOADING]: "Предзагрузка",
	[VideoStates.PRELOADED]: "Предзагружено",
	[VideoStates.PRELOAD_FAIL]: "Предзагрузка провалена",
	[VideoStates.DONE]: "Готово",
	[VideoStates.PREVIEW_PENDING]: 'Ожидание выбора превью',
	[VideoStates.PREVIEW_FAIL]: 'Ошибка загрузки превью',
	[VideoStates.PREVIEW_OK]: 'Превью загружено',
	[VideoStates.META_PENDING]: 'Ожидается заполнение метаданных',
	[VideoStates.META_OK]: 'Метаданные загружены',
	[VideoStates.META_FAIL]: 'Ошибка загрузки метаданных',
	[VideoStates.VIDEO_DOWNLOAD_ERROR]: 'Ошибка скачивания видео',
	[VideoStates.VIDEO_DOWNLOAD_PENDING]: 'В очереди на скачивание',
	[VideoStates.VIDEO_DOWNLOADING]: 'Скачивание',
	[VideoStates.VIDEO_DOWNLOADED]: 'Скачано',
	[VideoStates.VIDEO_PRELOAD_PENDING]: 'В очереди на предзагрузку'
}

export const INTEGRATION_STATUS_TEXT_RU: Record<IntegrationStates, string> = {
	[IntegrationStates.NOT_INSTALLED]: 'Не установлено',
	[IntegrationStates.DOWNLOADING]: 'Скачивание',
	[IntegrationStates.ERROR]: 'Ошибка',
	[IntegrationStates.INSTALLED]: 'Установлено'
}

interface ErrorControllerResponseMiss{
	show: true;
	text: string;
}
interface ErrorControllerResponseHit{
	show: false;
}
type ErrorControllerResponse = ErrorControllerResponseMiss | ErrorControllerResponseHit;

export class ErrorController{

	private lastError: VenceError;
	private currentSpokenErrLang = VENCE_ERROR_MESSAGES_RU;
	private currentSpokenStatusLang = VENCE_STATUS_TEXT_RU;

	constructor(){
		this.lastError = VenceError.VENCE_OK;
	}

	private isVenceError(errCode: number): errCode is VenceError{
		return errCode in this.currentSpokenErrLang;
	}
	private isVenceVideoStatus(statusCode: number): statusCode is VideoStates{
		return statusCode in this.currentSpokenStatusLang;
	}

	getErrText(errCode: number): ErrorControllerResponse{
		if(this.lastError === errCode){
			return {show: false}
		}
		const errText = this.isVenceError(errCode) ? this.currentSpokenErrLang[errCode] : 'Неизвестная ошибка'
		this.lastError = errCode;
		return {
			show: true,
			text: errText
		}
	}
	getVideoStatusText(videoStatus: number){
		return this.isVenceVideoStatus(videoStatus) ? this.currentSpokenStatusLang[videoStatus] : 'Неизвестный статус';
	}
}