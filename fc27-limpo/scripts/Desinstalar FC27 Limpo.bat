@echo off
title Desinstalar FC27 Limpo
echo ==================================================
echo   Desinstalar FC27 Limpo
echo ==================================================
echo.
echo Isto vai:
echo  - devolver o fcsetup.ini original (se houver backup)
echo  - apagar os atalhos "FC 27 (...Hz Limpo)" da Area de Trabalho
echo  - apagar os arquivos mestres criados pelo instalador
echo  - apagar esta pasta "FC27 Limpo"
echo.
choice /C SN /M "Deseja continuar"
if errorlevel 2 exit /b 0

set "FCDIR=%LOCALAPPDATA%\EA SPORTS FC 27"
set "DESK=%USERPROFILE%\Desktop"
for /f "usebackq delims=" %%D in (`powershell -NoProfile -Command "[Environment]::GetFolderPath('Desktop')" 2^>nul`) do set "DESK=%%D"

if exist "%FCDIR%\fcsetup.ini" attrib -r "%FCDIR%\fcsetup.ini"
if exist "%FCDIR%\fcsetup.backup_original.ini" (
  copy /y "%FCDIR%\fcsetup.backup_original.ini" "%FCDIR%\fcsetup.ini" >nul
  echo OK! fcsetup.ini original restaurado.
) else (
  echo Aviso: nao havia backup do fcsetup.ini original. O fcsetup.ini atual foi mantido.
)

if exist "%~dp0atalhos.txt" (
  for /f "usebackq delims=" %%L in ("%~dp0atalhos.txt") do (
    if exist "%DESK%\%%L" del /f /q "%DESK%\%%L"
    if exist "%USERPROFILE%\Desktop\%%L" del /f /q "%USERPROFILE%\Desktop\%%L"
  )
)
if exist "%DESK%\FC 27 (*Hz Limpo).lnk" del /f /q "%DESK%\FC 27 (*Hz Limpo).lnk"
echo OK! Atalhos removidos.

if exist "%FCDIR%\fcsetup.master_*hz.ini" del /f /q "%FCDIR%\fcsetup.master_*hz.ini"
echo OK! Arquivos mestres removidos.

echo.
echo Tudo pronto! Esta pasta sera apagada agora.
ping -n 4 127.0.0.1 >nul
set "DELDIR=%~dp0"
if "%DELDIR:~-1%"=="\" set "DELDIR=%DELDIR:~0,-1%"
cd /d "%TEMP%"
(echo ping -n 3 127.0.0.1 ^>nul
echo rmdir /s /q "%DELDIR%"
echo del /f /q "%%~f0") > "%TEMP%\fc27limpo_apagar.bat"
start "" /min cmd /c "%TEMP%\fc27limpo_apagar.bat"
exit /b 0
