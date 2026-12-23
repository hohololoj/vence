import type { Subprocess } from 'bun';
import path from 'node:path';
import { mkdirSync } from 'node:fs';

const colors = {
  reset: '\x1b[0m',
  yellow: '\x1b[33m',
  red: '\x1b[31m',
  green: '\x1b[32m',
  cyan: '\x1b[36m',
};

// Безопасное убийство дерева процессов в Windows
function killProcessTree(proc: Subprocess | null) {
  if (!proc || proc.exitCode !== null) return;
  try {
    Bun.spawnSync(['taskkill', '/pid', String(proc.pid), '/f', '/t'], {
      stdout: 'ignore',
      stderr: 'ignore',
    });
  } catch {
    proc.kill();
  }
}

class DevDashboard {
  // Vite
  viteProc: Subprocess | null = null;
  viteStatus = 'Запуск...';
  viteLogs: string[] = [];

  // C++ Build
  buildStatus = 'Ожидание команды';
  buildOutput: string[] = [];

  // C++ App (vence.exe)
  appProc: Subprocess | null = null;
  appStatus = 'Остановлен';
  appLogs: string[] = [];

  // Ввод пользователя
  inputBuffer = '';
  private isDrawing = false;

  // Проверка, жив ли процесс vence.exe прямо сейчас
  isAppRunning(): boolean {
    return this.appProc !== null && this.appProc.exitCode === null;
  }

  draw() {
    if (this.isDrawing) return;
    this.isDrawing = true;

    const appPidStr = this.isAppRunning() ? ` (PID: ${this.appProc!.pid})` : '';

    const frame = [
      '\x1b[2J\x1b[H', // Очистка экрана и возврат курсора в начало
      `${colors.cyan}=== VITE SERVER [${this.viteStatus}] ===${colors.reset}`,
      ...this.viteLogs.slice(-5),

      `\n${colors.cyan}=== VENCE.EXE [${this.appStatus}${appPidStr}] ===${colors.reset}`,
      ...this.appLogs.slice(-5),

      `\n${colors.cyan}=== C++ BUILD [${this.buildStatus}] ===${colors.reset}`,
      ...this.buildOutput.slice(-15),

      '\n--------------------------------------------------',
      'Команды: run | stop | build | clear | exit',
      `> ${this.inputBuffer}`,
    ].join('\n');

    process.stdout.write(frame);
    this.isDrawing = false;
  }
}

const ui = new DevDashboard();

// Страховка: при выходе из скрипта убиваем и Vite, и vence.exe
function cleanup() {
  killProcessTree(ui.appProc);
  killProcessTree(ui.viteProc);
}
process.on('exit', cleanup);
process.on('SIGINT', () => {
  cleanup();
  process.exit(0);
});

// Читалка потоков для фоновых процессов (Vite и vence.exe)
async function pipeStreamToArray(
  stream: ReadableStream<Uint8Array>,
  targetArray: string[],
  maxLines = 50
) {
  const decoder = new TextDecoder();
  for await (const chunk of stream) {
    const lines = decoder.decode(chunk).split(/\r?\n/).filter(Boolean);
    if (lines.length > 0) {
      targetArray.push(...lines);
      if (targetArray.length > maxLines) {
        targetArray.splice(0, targetArray.length - maxLines);
      }
      ui.draw();
    }
  }
}

// --- 1. Запуск Vite ---
function startVite() {
  const proc = Bun.spawn(['npm', 'run', 'dev'], {
    cwd: 'src/gui/src',
    stdout: 'pipe',
    stderr: 'pipe',
  });

  ui.viteProc = proc;
  ui.viteStatus = `${colors.green}Работает${colors.reset}`;
  ui.draw();

  pipeStreamToArray(proc.stdout, ui.viteLogs);
  pipeStreamToArray(proc.stderr, ui.viteLogs);

  proc.exited.then((code) => {
    ui.viteStatus = `${colors.red}Упал (код ${code})${colors.reset}`;
    ui.draw();
  });
}

// --- 2. Запуск / Перезапуск vence.exe ---
function startApp() {
  // Если уже запущен — сначала гасим старый экземпляр
  if (ui.isAppRunning()) {
    killProcessTree(ui.appProc);
  }

  const exePath = path.resolve('src', 'bin', 'dist', 'vence.exe');
  const exeDir = path.dirname(exePath);

  ui.appLogs = [];
  try {
    const proc = Bun.spawn([exePath], {
      cwd: exeDir, // Запускаем в папке с exe, чтобы он видел свои конфиги/ресурсы рядом
      stdout: 'pipe',
      stderr: 'pipe',
    });

    ui.appProc = proc;
    ui.appStatus = `${colors.green}Активен${colors.reset}`;
    ui.draw();

    pipeStreamToArray(proc.stdout, ui.appLogs);
    pipeStreamToArray(proc.stderr, ui.appLogs);

    // Следим, если vence.exe закроется сам или упадет
    proc.exited.then((code) => {
      // Меняем статус только если это всё еще текущий процесс, а не убитый при перезапуске
      if (ui.appProc === proc) {
        ui.appProc = null;
        ui.appStatus =
          code === 0
            ? 'Завершен (код 0)'
            : `${colors.red}Завершен с ошибкой (${code})${colors.reset}`;
        ui.draw();
      }
    });
  } catch (err) {
    ui.appProc = null;
    ui.appStatus = `${colors.red}Ошибка запуска (файл не найден?)${colors.reset}`;
    ui.draw();
  }
}

function stopApp() {
  if (ui.isAppRunning()) {
    killProcessTree(ui.appProc);
    ui.appProc = null;
    ui.appStatus = 'Остановлен вручную';
    ui.draw();
  }
}

// --- 3. Сборка C++ с умным перезапуском ---
async function runBuild() {
  // Запоминаем, работал ли vence.exe до начала сборки
  const wasRunning = ui.isAppRunning();

  if (wasRunning) {
    ui.appStatus = `${colors.yellow}Остановлен на время сборки...${colors.reset}`;
    killProcessTree(ui.appProc);
    ui.appProc = null;
  }

  ui.buildStatus = `${colors.yellow}Сборка...${colors.reset}`;
  ui.buildOutput = [];
  ui.draw();

  const proc = Bun.spawn(['cmd', '/c', 'build.bat'], {
	cwd: 'src/bin',
    stdout: 'pipe',
    stderr: 'pipe',
  });

  const [out, err, code] = await Promise.all([
    new Response(proc.stdout).text(),
    new Response(proc.stderr).text(),
    proc.exited,
  ]);

  const lines = `${out}\n${err}`.split(/\r?\n/);
  const warnings: string[] = [];
  const errors: string[] = [];

  for (const line of lines) {
    const trimmed = line.trim();
    if (!trimmed) continue;

    if (/\bwarning\b/i.test(trimmed)) {
      warnings.push(`${colors.yellow}${trimmed}${colors.reset}`);
    } else if (/\b(error|fatal error|LNK\d+)\b/i.test(trimmed)) {
      errors.push(`${colors.red}${trimmed}${colors.reset}`);
    }
  }

  ui.buildOutput = [...warnings, ...errors];

  const isSuccess = code === 0 && errors.length === 0;
  ui.buildStatus = isSuccess
    ? `${colors.green}Успешно (варнингов: ${warnings.length})${colors.reset}`
    : `${colors.red}Ошибка сборки (код ${code})${colors.reset}`;

  // Если до сборки приложение работало и компиляция прошла без ошибок — перезапускаем!
  if (wasRunning) {
    if (isSuccess) {
      startApp();
    } else {
      ui.appStatus = `${colors.red}Не запущен (ошибка сборки)${colors.reset}`;
    }
  }

  ui.draw();
}

// --- 4. Обработка клавиатуры ---
process.stdin.setRawMode(true);
process.stdin.resume();
process.stdin.setEncoding('utf8');

process.stdin.on('data', (key: string) => {
  // Ctrl+C
  if (key === '\u0003') {
    cleanup();
    process.exit(0);
  }

  // Enter
  if (key === '\r' || key === '\n') {
    const cmd = ui.inputBuffer.trim().toLowerCase();
    ui.inputBuffer = '';

    if (cmd === 'run') {
      startApp();
    } else if (cmd === 'stop') {
      stopApp();
    } else if (cmd === 'build') {
      runBuild();
    } else if (cmd === 'clear') {
      ui.viteLogs = [];
      ui.appLogs = [];
      ui.buildOutput = [];
    } else if (cmd === 'exit') {
      cleanup();
      process.exit(0);
    }

    ui.draw();
    return;
  }

  // Backspace
  if (key === '\u007f' || key === '\b') {
    ui.inputBuffer = ui.inputBuffer.slice(0, -1);
    ui.draw();
    return;
  }

  // Игнорируем управляющие последовательности (стрелочки и т.д.)
  if (key.startsWith('\x1b')) return;

  ui.inputBuffer += key;
  ui.draw();
});

// Старт
ui.draw();
startVite();
