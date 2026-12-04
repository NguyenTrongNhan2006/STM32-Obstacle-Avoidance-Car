@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Build + nap firmware. Chay tu dau cung duoc, script tu chuyen ve thu muc Firmware.
rem   tools\flash.bat [debug^|release] [--build-only] [--openocd]
rem   --build-only  chi build, khong cham phan cung
rem   --openocd     nap bang OpenOCD thay vi STM32CubeProgrammer
rem Bien moi truong tuy chon: STM32_PROGRAMMER_CLI, OPENOCD_EXE, OPENOCD_EXTRA ^(xem flash_openocd.bat^).
rem CHUA CHAY THU tren board va tren Windows: tac gia viet tren Linux, khong co ST-Link.

set "PRESET=debug"
set "BUILD_ONLY=0"
set "USE_OPENOCD=0"

:parse
if "%~1"=="" goto parsed
if /i "%~1"=="--help" goto help
if /i "%~1"=="-h" goto help
if /i "%~1"=="--build-only" (
    set "BUILD_ONLY=1"
    shift
    goto parse
)
if /i "%~1"=="--openocd" (
    set "USE_OPENOCD=1"
    shift
    goto parse
)
if /i "%~1"=="debug" (
    set "PRESET=debug"
    shift
    goto parse
)
if /i "%~1"=="release" (
    set "PRESET=release"
    shift
    goto parse
)
echo [ERROR] Tham so khong hop le: %~1
goto invalid_args
:parsed

pushd "%~dp0.."
if errorlevel 1 exit /b 1

for %%T in (cmake.exe ninja.exe arm-none-eabi-gcc.exe) do (
    where /q %%T
    if errorlevel 1 (
        echo [ERROR] Khong thay %%T trong PATH.
        goto fail
    )
)

if "%BUILD_ONLY%"=="1" goto tools_ok
if "%USE_OPENOCD%"=="1" (
    if defined OPENOCD_EXE (
        if not exist "%OPENOCD_EXE%" (
            echo [ERROR] OPENOCD_EXE tro toi file khong ton tai.
            goto fail
        )
    ) else (
        where /q openocd.exe
        if errorlevel 1 (
            echo [ERROR] Khong thay openocd.exe trong PATH. Dat OPENOCD_EXE hoac them vao PATH.
            goto fail
        )
    )
) else (
    if defined STM32_PROGRAMMER_CLI (
        if not exist "%STM32_PROGRAMMER_CLI%" (
            echo [ERROR] STM32_PROGRAMMER_CLI tro toi file khong ton tai.
            goto fail
        )
    ) else (
        where /q STM32_Programmer_CLI.exe
        if errorlevel 1 (
            echo [ERROR] Khong thay STM32_Programmer_CLI.exe trong PATH. Them thu muc bin cua STM32CubeProgrammer, hoac dat STM32_PROGRAMMER_CLI.
            goto fail
        )
    )
)
:tools_ok

echo [CONFIGURE] preset %PRESET%
cmake --preset %PRESET%
if errorlevel 1 goto fail
echo [BUILD] preset %PRESET%
cmake --build --preset %PRESET%
if errorlevel 1 goto fail

rem Duong dan tuong doi, khong co dau cach: OpenOCD/Tcl khong can quote them.
set "ELF=build\%PRESET%\obstacle_car.elf"
if not exist "%ELF%" (
    echo [ERROR] Khong thay %ELF% sau khi build.
    goto fail
)
echo [OK] Built %ELF%
if "%BUILD_ONLY%"=="1" goto success

if "%USE_OPENOCD%"=="1" goto flash_openocd

set "PROG=STM32_Programmer_CLI.exe"
if defined STM32_PROGRAMMER_CLI set "PROG=%STM32_PROGRAMMER_CLI%"
echo [FLASH] ST-LINK qua SWD bang STM32CubeProgrammer
"%PROG%" -c port=SWD mode=UR -w "%ELF%" -v -rst
if errorlevel 1 goto fail
goto flashed

:flash_openocd
set "OCD=openocd.exe"
if defined OPENOCD_EXE set "OCD=%OPENOCD_EXE%"
set "ELF_FWD=%ELF:\=/%"
echo [FLASH] ST-LINK qua SWD bang OpenOCD
"%OCD%" %OPENOCD_EXTRA% -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program %ELF_FWD% verify reset exit"
if errorlevel 1 goto fail

:flashed
echo [OK] Da nap, kiem tra va reset. Mo terminal UART 115200 8N1 de doc log.

:success
popd
exit /b 0

:fail
echo [ERROR] That bai, xem output phia tren. Khong nap tiep.
popd
exit /b 1

:invalid_args
echo Dung: tools\flash.bat [debug^|release] [--build-only] [--openocd]
exit /b 2

:help
echo Dung: tools\flash.bat [debug^|release] [--build-only] [--openocd]
echo Build firmware bang CMake preset, roi nap, kiem tra va reset qua ST-LINK.
echo   debug^|release  preset build, mac dinh debug
echo   --build-only   chi tao build\^<preset^>\obstacle_car.elf, khong cham phan cung
echo   --openocd      nap bang OpenOCD thay vi STM32CubeProgrammer
exit /b 0
