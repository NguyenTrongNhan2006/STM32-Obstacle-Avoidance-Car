@echo off
rem Nap firmware bang OpenOCD (duong phu). Khong build: chay cmake --build --preset <debug|release> truoc,
rem hoac dung tools\flash.bat.
rem   tools\flash_openocd.bat            -> build\debug\obstacle_car.elf
rem   tools\flash_openocd.bat release    -> build\release\obstacle_car.elf
rem Doi duong dan OpenOCD bang bien moi truong OPENOCD_EXE neu no khong nam trong PATH.
rem Neu bao sai ID chip ^(board Blue Pill clone^), them: set OPENOCD_EXTRA=-c "set CPUTAPID 0x2ba01477"
rem CHUA CHAY THU tren board: tac gia viet tren Linux, khong co ST-Link.
setlocal
set "PRESET=%~1"
if "%PRESET%"=="" set "PRESET=debug"
if /i not "%PRESET%"=="debug" if /i not "%PRESET%"=="release" (
  echo Preset khong hop le: %PRESET% ^(chi debug hoac release^)
  exit /b 2
)
set "OCD=openocd"
if defined OPENOCD_EXE set "OCD=%OPENOCD_EXE%"

cd /d "%~dp0.." || exit /b 1
set "ELF=build\%PRESET%\obstacle_car.elf"
if not exist "%ELF%" (
  echo Khong thay %ELF%. Build truoc.
  exit /b 1
)
set "ELF_FWD=%ELF:\=/%"

"%OCD%" %OPENOCD_EXTRA% -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program %ELF_FWD% verify reset exit"
if errorlevel 1 (
  echo.
  echo OpenOCD that bai. Xem thong bao phia tren.
  exit /b 1
)
echo == Xong. Mo terminal UART 115200 8N1 de doc log ==
exit /b 0
