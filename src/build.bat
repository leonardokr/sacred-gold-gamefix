@echo off
setlocal
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat" (
    call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars32.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" (
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat"
) else (
    echo Visual Studio 32-bit compiler environment not found. Run this from a Developer Command Prompt.
)

cd /d "%~dp0"
if not exist "..\bin" mkdir "..\bin"
cl.exe /nologo /LD /O2 /GS- /Fe:..\bin\sacred-gamefix.dll gamefix.c /link /SUBSYSTEM:WINDOWS,5.01 user32.lib
copy /y ..\bin\sacred-gamefix.dll ..\sacred-gamefix.dll

if exist "C:\Program Files (x86)\Steam\steamapps\common\Sacred Gold\mods" (
    copy /y ..\bin\sacred-gamefix.dll "C:\Program Files (x86)\Steam\steamapps\common\Sacred Gold\mods\sacred-gamefix.dll"
    if exist "sacred_gamefix.ini" (
        copy /y sacred_gamefix.ini "C:\Program Files (x86)\Steam\steamapps\common\Sacred Gold\sacred_gamefix.ini"
    )
    echo Copied sacred-gamefix.dll directly to Sacred Gold mods folder.
)

echo Done. Output at bin\sacred-gamefix.dll and ..\sacred-gamefix.dll

