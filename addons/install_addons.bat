@echo off
rem Creatures 1 Community Update Pack Installer (Windows 95 / 98 / NT4 / 2000 compatible)
rem Usage: run from inside the addons folder:
rem   install_addons.bat "C:\Program Files\Creatures"

if "%1"=="" goto usage

echo Installing Creatures 1 Community Update Pack data into %1 ...

if not exist "%1\Backup" mkdir "%1\Backup"
if exist "%1\Eden.sfc" if not exist "%1\Backup\Eden.sfc.bak" copy "%1\Eden.sfc" "%1\Backup\Eden.sfc.bak"

xcopy "official_updates\*.*" "%1\" /S /E /I /Y
xcopy "life_kit_1\*.*" "%1\" /S /E /I /Y
xcopy "object_packs\*.*" "%1\" /S /E /I /Y
xcopy "christmas_packs\*.*" "%1\" /S /E /I /Y
xcopy "official_breeds\*.*" "%1\" /S /E /I /Y

echo Done! Copy the 10 rebuilt .exe files from build\bin\ into %1
echo to finish installing the full Creatures 1 Community Update Pack.
goto end

:usage
echo Usage: install_addons.bat "C:\Program Files\Creatures"
echo Run this script from inside the addons folder.

:end
