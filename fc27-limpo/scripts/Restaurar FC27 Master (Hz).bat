@echo off
title Restaurar FC27 Master ({{HZ}}Hz)
set "FCDIR=%LOCALAPPDATA%\EA SPORTS FC 27"
set "MASTER=%FCDIR%\{{MASTER}}"
set "TARGET=%FCDIR%\fcsetup.ini"
if not exist "%MASTER%" (
  echo ERRO: {{MASTER}} nao encontrado em:
  echo %FCDIR%
  pause
  exit /b 1
)
if exist "%TARGET%" attrib -r "%TARGET%"
copy /y "%MASTER%" "%TARGET%" >nul
if %errorlevel%==0 (
  echo ==========================================
  echo  OK! {{MASTER}} aplicado no fcsetup.ini!
  echo ==========================================
) else (
  echo ERRO ao copiar o arquivo. Feche o jogo e tente novamente.
  pause
  exit /b 1
)
ping -n 3 127.0.0.1 >nul
