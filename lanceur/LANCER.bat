@echo off
setlocal
cd /d "%~dp0"
title Persona 5 Recomp
if not exist "input\EBOOT.elf" (echo ERREUR : input\EBOOT.elf est introuvable. & call :pause & exit /b 1)
if not exist "Game\PS3_GAME\USRDIR\hdd.cpk" (echo ERREUR : Game\PS3_GAME\USRDIR\hdd.cpk est introuvable. & call :pause & exit /b 1)
if not exist "Persona5Recomp.exe" (echo ERREUR : Persona5Recomp.exe est introuvable. & call :pause & exit /b 1)
if not exist "hdd0\game" mkdir "hdd0\game"
if not exist "logs" mkdir "logs"
if not exist "shaders" mkdir "shaders"
if not exist "hdd1\cache\NPEB02436" mkdir "hdd1\cache\NPEB02436"
set "PS3_VFS_ROOT=%~dp0Game"
set "PS3_HDD0_ROOT=%~dp0hdd0"
set "PS3_HDD1_ROOT=%~dp0hdd1"
set "PS3_TITLE=Persona 5 Recomp"
set "PS3_FSLOG=1"
set "PS3_VERBOSE=0"
set "PS3RECOMP_DXBC_CACHE=%~dp0shaders"
set "SPU_FLOAT_RZ=1"
set "PS3RECOMP_REMAP_FLAT=1"
set "RSX_ENCODE_THREAD=1"
set "RSX_VCACHE=0"
set "RSX_VFETCH_THREAD=2"
rem Reglages du joueur : une ligne NOM=valeur, les lignes qui commencent par # sont ignorees.
if exist "REGLAGES.txt" for /f "usebackq eol=# tokens=1,* delims==" %%A in ("REGLAGES.txt") do set "%%A=%%B"
echo Si le jeu plante, d'autres reglages sont essayes tout seuls (4 essais au maximum).
echo.
call :essai 1 "reglages normaux"
if not defined PLANTE goto fin
set "RSX_D3D12_DRED=0"
call :essai 2 "sans diagnostic GPU"
if not defined PLANTE goto fin
set "RSX_GPU_HEAP=0"
call :essai 3 "memoire GPU simple"
if not defined PLANTE goto fin
set "RSX_D3D12_WARP=1"
call :essai 4 "sans la carte graphique, tres lent"
:fin
echo.
if defined PLANTE echo Le jeu a plante. Le dossier logs contient de quoi comprendre pourquoi.
call :pause
if defined PLANTE exit /b 1
exit /b 0

rem Le lanceur definit P5_SANS_PAUSE : personne ne verrait la fenetre attendre.
:pause
if not defined P5_SANS_PAUSE pause
exit /b 0

:essai
set "PLANTE="
echo Essai %1 : %~2
set "P5_CRASH_FILE=%~dp0logs\crash%1.txt"
.\Persona5Recomp.exe "input\EBOOT.elf" "%~dp0Game" > "logs\run%1.log" 2>&1
set "CODE=%ERRORLEVEL%"
>> "logs\run%1.log" echo [bat] code de sortie %CODE%
for %%V in (version-*.txt) do >> "logs\run%1.log" echo [bat] %%~nV
>> "logs\run%1.log" echo [bat] reglages RSX_SCALE=%RSX_SCALE% RSX_DISPLAY=%RSX_DISPLAY%
if %CODE% LSS 0 set "PLANTE=1"
if defined PLANTE echo    plantage, code %CODE%
exit /b 0
