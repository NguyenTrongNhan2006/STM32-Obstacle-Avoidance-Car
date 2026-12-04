@echo off
rem Build + nap firmware bang STM32CubeProgrammer CLI (duong chinh).
rem   tools\flash.bat            -> preset debug
rem   tools\flash.bat release    -> preset release
rem Doi duong dan CLI bang bien moi truong STM32_PROGRAMMER_CLI neu no khong nam trong PATH.
rem CHUA CHAY THU tren board: tac gia viet tren Linux, khong co ST-Link.
setlocal
set "PRESET=%~1"
if "%PRESET%"=="" set "PRESET=debug"
if /i not "%PRESET%"=="debug" if /i not "%PRESET%"=="release" (
  echo Preset khong hop le: %PRESET% ^(chi debug hoac release^)
  exit /b 2
)
set "PROG=STM32_Programmer_CLI"
if defined STM32_PROGRAMMER_CLI set "PROG=%STM32_PROGRAMMER_CLI%"

cd /d "%~dp0.." || exit /b 1

echo == Configure %PRESET% ==
cmake --preset %PRESET% || goto :fail
echo == Build %PRESET% ==
cmake --build --preset %PRESET% || goto :fail

set "BIN=build\%PRESET%\obstacle_car.bin"
if not exist "%BIN%" (
  echo Khong thay %BIN% sau khi build.
  exit /b 1
)

echo == Nap %BIN% qua SWD ==
"%PROG%" -c port=SWD mode=UR -w "%BIN%" 0x08000000 -v -rst || goto :fail
echo == Xong. Mo terminal UART 115200 8N1 de doc log ==
exit /b 0

:fail
echo.
echo LOI o buoc tren ^(ma %errorlevel%^). Dung lai, khong nap tiep.
exit /b 1
