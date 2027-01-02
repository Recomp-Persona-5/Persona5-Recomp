@echo off
rem Resume la derniere partie en quelques lignes a partager : configuration et FPS. Rien n'est envoye.
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "RAPPORT_FPS.ps1" %*
if not defined P5_SANS_PAUSE pause
