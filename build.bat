@echo off
rem Builds Wolfenstein 3D and/or Spear of Destiny on Windows with CMake and
rem Visual Studio. The finished programs are copied into the folder "bin".
rem (With MSYS2, use build.sh instead.)
rem
rem   build.bat                asks which game to build
rem   build.bat sod            builds Spear of Destiny
rem   build.bat wl6 sod        builds both
rem   build.bat all            builds all four versions
rem
rem Games:
rem   wl6   Wolfenstein 3D registered (.WL6 files)          - bin\wolf3d.exe
rem   wl1   Wolfenstein 3D shareware (.WL1 files)           - bin\wolf3d-shareware.exe
rem   sod   Spear of Destiny (.SOD files, also mission disks) - bin\spear.exe
rem   sdm   Spear of Destiny demo (.SDM files)              - bin\spear-demo.exe
rem
rem Options (after the games):
rem   debug   debug build, named with -debug at the end (bin\spear-debug.exe)
rem   clean   delete the previous build of the game first
rem
rem SDL3: set SDL3_DIR to the folder of the extracted SDL3 development package
rem first, e.g.:   set SDL3_DIR=C:\libs\SDL3-3.4.8

setlocal EnableDelayedExpansion
cd /d "%~dp0"

set "GAMES="
set "TYPE=Release"
set "SUFFIX="
set "CLEAN=0"

:parse
if "%~1"=="" goto parsed
set "ARG=%~1"
set "OK=0"
for %%G in (wl6 wl1 sod sdm) do if /i "!ARG!"=="%%G" (set "GAMES=!GAMES! %%G" & set "OK=1")
if /i "!ARG!"=="all" (set "GAMES=wl6 wl1 sod sdm" & set "OK=1")
if /i "!ARG!"=="debug" (set "TYPE=Debug" & set "SUFFIX=-debug" & set "OK=1")
if /i "!ARG!"=="clean" (set "CLEAN=1" & set "OK=1")
if "!OK!"=="0" (
    echo Unknown argument: !ARG!
    echo Use one of: wl6 wl1 sod sdm all debug clean
    exit /b 1
)
shift
goto parse

:parsed
if not "!GAMES!"=="" goto build

echo Which game do you want to build?
echo   1^) Wolfenstein 3D (registered, .WL6^)
echo   2^) Wolfenstein 3D shareware (.WL1^)
echo   3^) Spear of Destiny (.SOD, also the mission disks^)
echo   4^) Spear of Destiny demo (.SDM^)
echo   5^) Wolfenstein 3D and Spear of Destiny (1 and 3^)
echo   6^) All of them
set "CHOICE="
set /p "CHOICE=Choice [1-6]: "
if "!CHOICE!"=="1" set "GAMES=wl6"
if "!CHOICE!"=="2" set "GAMES=wl1"
if "!CHOICE!"=="3" set "GAMES=sod"
if "!CHOICE!"=="4" set "GAMES=sdm"
if "!CHOICE!"=="5" set "GAMES=wl6 sod"
if "!CHOICE!"=="6" set "GAMES=wl6 wl1 sod sdm"
if "!GAMES!"=="" (
    echo Invalid choice.
    exit /b 1
)

:build
where cmake >nul 2>nul
if errorlevel 1 (
    echo CMake was not found. Run this from the "Developer Command Prompt for VS"
    echo or the "Developer PowerShell for VS", or install CMake.
    exit /b 1
)

set "PREFIX="
if defined SDL3_DIR set PREFIX="-DCMAKE_PREFIX_PATH=%SDL3_DIR%"

if not exist bin mkdir bin

for %%G in (!GAMES!) do (
    call :buildone %%G
    if errorlevel 1 exit /b 1
)

echo.
echo Done. Built:
for %%G in (!GAMES!) do (
    call :name %%G
    echo   bin\!NAME!!SUFFIX!.exe
)
echo Copy the game data files next to the program (or the program next to them^).
exit /b 0


rem ---- builds one game -------------------------------------------------------
:buildone
call :name %1
set "DIR=build-%1"
if "%TYPE%"=="Debug" set "DIR=build-%1-debug"
if "%CLEAN%"=="1" if exist "%DIR%" rmdir /s /q "%DIR%"

echo === Building %NAME%%SUFFIX% (%1)
cmake -S . -B "%DIR%" -DGAME=%1 -DCMAKE_BUILD_TYPE=%TYPE% %PREFIX%
if errorlevel 1 exit /b 1
cmake --build "%DIR%" --config %TYPE% --parallel
if errorlevel 1 exit /b 1

rem Visual Studio puts the program into a subfolder named after the build type
set "EXE="
if exist "%DIR%\%NAME%.exe" set "EXE=%DIR%\%NAME%.exe"
if exist "%DIR%\%TYPE%\%NAME%.exe" set "EXE=%DIR%\%TYPE%\%NAME%.exe"
if "%EXE%"=="" (
    echo Could not find %NAME%.exe in %DIR%
    exit /b 1
)
copy /y "%EXE%" "bin\%NAME%%SUFFIX%.exe" >nul
if errorlevel 1 exit /b 1
for %%F in ("%EXE%") do if exist "%%~dpFSDL3.dll" copy /y "%%~dpFSDL3.dll" bin\ >nul
exit /b 0


rem ---- sets NAME to the program name of a game -------------------------------
:name
if "%1"=="wl6" set "NAME=wolf3d"
if "%1"=="wl1" set "NAME=wolf3d-shareware"
if "%1"=="sod" set "NAME=spear"
if "%1"=="sdm" set "NAME=spear-demo"
exit /b 0
