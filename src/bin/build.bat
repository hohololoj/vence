@echo off
setlocal

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1
if errorlevel 1 (
    echo [ERROR] Couldnt call vcvarsall.bat
    exit /b 1
)

if not exist dist      mkdir dist
if not exist dist\obj  mkdir dist\obj

cl.exe ^
    /utf-8 ^
    /nologo ^
    /W4 ^
    /MP ^
    /EHsc ^
    /std:c++20 ^
    /MD ^
    /O2 ^
    /Zi ^
    /Fo"dist\obj\\" ^
    /Fe:dist\vence.exe ^
    vence.cpp ^
    api.cpp ^
    server.cpp ^
    db.cpp ^
    include\ferret.cpp ^
    include\miniz\miniz.c ^
    include\sqlite3.c ^
    loader.cpp ^
    settings.cpp ^
    HTTPLoader.cpp ^
    /Iinclude ^
    /D_WIN32_WINNT=0x0A00 ^
    /DUNICODE ^
    /D_UNICODE ^
    include\WebView2LoaderStatic.lib ^
    user32.lib ole32.lib oleaut32.lib comctl32.lib shell32.lib advapi32.lib uuid.lib ^
    /link /SUBSYSTEM:WINDOWS /DEBUG > dist\build.log 2>&1

if errorlevel 1 (
    echo [ERROR] Build failed:
    echo.
    findstr /i /r /c:"error [A-Z0-9]*:" /c:"LNK[0-9]*:" dist\build.log
    echo.
    echo Full log saved to dist\build.log
    exit /b 1
)

del dist\build.log 2>nul
echo [OK] dist\vence.exe
endlocal
