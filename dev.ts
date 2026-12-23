import { spawn } from 'node:child_process';
import path from 'node:path';

function spawnVite(){
	return Bun.spawn(['npm', 'run', 'dev'], {
		cwd: 'src/gui/src',
		stdout: 'pipe',
		stderr: 'pipe'
	});
}

async function pipeViteLogs(stream: ReadableStream<Uint8Array>) {
  const decoder = new TextDecoder();
  for await (const chunk of stream) {
    const text = decoder.decode(chunk);
    // \r — в начало строки, \x1b[K — стереть всё до конца строки (убирает старую "> ")
    process.stdout.write(`\r\x1b[K${text}`);
    // Если сообщение Vite закончилось переносом строки, рисуем стрелку заново
    if (text.endsWith('\n')) {
      process.stdout.write('> ');
    }
  }
}

const colors = {
	reset: '\x1b[0m',
	yellow: '\x1b[33m',
	red: '\x1b[31m',
	green: '\x1b[32m',
	gray: '\x1b[90m',
};

async function build() {
	console.log('\n[BUILD] Запуск сборки C++...');

	const build = Bun.spawn(['cmd', '/c', 'build.bat'], {
		cwd: 'src/bin',
		stdout: 'pipe', // Перехватываем стандартный вывод
		stderr: 'pipe', // Перехватываем поток ошибок
	});

	// Параллельно читаем оба потока до конца и дожидаемся завершения процесса
	const [stdoutText, stderrText, exitCode] = await Promise.all([
		new Response(build.stdout).text(),
		new Response(build.stderr).text(),
		build.exited,
	]);

	// Объединяем весь вывод и режем на строки (MSVC пишет всё в stdout, GCC/Clang — в stderr)
	const fullOutput = `${stdoutText}\n${stderrText}`;
	const lines = fullOutput.split(/\r?\n/);

	const warnings: string[] = [];
	const errors: string[] = [];

	for (const line of lines) {
		const trimmed = line.trim();
		if (!trimmed) continue;

		// Регулярки подходят для MSVC (warning C1234 / error C1234), GCC/Clang (warning: / error:) и линковщика (LNK)
		if (/\bwarning\b/i.test(trimmed)) {
			warnings.push(trimmed);
		} else if (/\b(error|fatal error|LNK\d+)\b/i.test(trimmed)) {
			errors.push(trimmed);
		}
	}

	// 1. Выводим варнинги желтым (или закомментируйте этот блок, чтобы полностью их скрыть)
	if (warnings.length > 0) {
		console.log(`\n${colors.yellow}=== WARNINGS (${warnings.length}) ===${colors.reset}`);
		for (const w of warnings) {
			console.log(`${colors.yellow}${w}${colors.reset}`);
		}
	}

	// 2. Выводим ошибки красным в самом конце
	if (errors.length > 0) {
		console.log(`\n${colors.red}=== ERRORS (${errors.length}) ===${colors.reset}`);
		for (const e of errors) {
			console.log(`${colors.red}${e}${colors.reset}`);
		}
	}

	// Итоговый статус
	if (exitCode === 0 && errors.length === 0) {
		console.log(`\n${colors.green}[BUILD] Успешно собрано (код 0)${colors.reset}\n`);
	} else {
		console.log(`\n${colors.red}[BUILD] Сборка провалена с кодом: ${exitCode}${colors.reset}\n`);
	}
}

async function main(){

	const viteProc = spawnVite();
	
	pipeViteLogs(viteProc.stdout);
	pipeViteLogs(viteProc.stderr);

	process.on('exit', () => viteProc.kill());

	process.stdout.write('> ');

	for await (const line of console) {
		const cmd = line.trim().toLowerCase();

		if (cmd === 'build') {
			await build();
		} else if (cmd === 'exit') {
			console.log('Завершение работы...');
			process.exit(0);
		} else if (cmd !== '') {
			console.log(`Неизвестная команда: "${cmd}". Доступно: build, exit`);
		}

		// Снова выводим стрелочку для следующей команды
		process.stdout.write('> ');
	}

}
main();