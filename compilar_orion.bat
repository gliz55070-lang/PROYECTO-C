@echo off
rem Compila y abre la aplicacion de escritorio "Llega Orion a la Luna?" (orion_app.c)
cd /d "%~dp0"
where gcc >nul 2>nul
if errorlevel 1 (
    echo No se encontro gcc. Instala MinGW-w64 o abri orion.exe directamente.
    pause
    exit /b 1
)
gcc -std=c99 -Wall -Wextra -O2 -mwindows -municode -static -o orion.exe orion_app.c -lcomctl32 -lgdi32 -lm
if errorlevel 1 (
    echo Hubo errores al compilar.
    pause
    exit /b 1
)
echo Listo: orion.exe
start "" orion.exe
