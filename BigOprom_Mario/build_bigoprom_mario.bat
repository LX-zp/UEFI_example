@echo off
REM ============================================================
REM  BigOprom_Mario build script (loader + Mario payload in one project)
REM
REM  Outputs:
REM    Build\<Platform>\DEBUG_VS2019\X64\BigOprom_Mario.rom   (stage 1 option ROM, EfiRom, <=32KB)
REM    Build\<Platform>\DEBUG_VS2019\X64\SmbUefi.efi          (stage 2 payload, from Mario\SmbUefi.inf)
REM    AppPkg\Applications\BigOprom_Mario\tools\OPmario.bin   (assembled 1MB flash image)
REM
REM  build.exe accepts only one -m per run, so the two modules are built in sequence.
REM ============================================================
cd /d E:\UEFI\UEFIWorkspace

set WORKSPACE=%CD%
set EDK_TOOLS_PATH=%CD%\edk2\BaseTools
set CONF_PATH=%CD%\edk2\Conf
set PACKAGES_PATH=%CD%\edk2;%CD%\edk2-libc
set NASM_PREFIX=E:\UEFI\NASM\
set IASL_PREFIX=E:\UEFI\ASL\

if exist "D:\VS2019\VC\Auxiliary\Build\vcvars64.bat" call "D:\VS2019\VC\Auxiliary\Build\vcvars64.bat" > NUL 2>&1

call edk2\edksetup.bat > NUL 2>&1

echo === [1/3] BigOprom_Mario (stage 1 option ROM loader) ===
call build -p edk2-libc\AppPkg\AppPkg.dsc -m edk2-libc\AppPkg\Applications\BigOprom_Mario\BigOprom_Mario.inf -a X64 -t VS2019 -b DEBUG
set RES1=%ERRORLEVEL%

echo === [2/3] Mario payload (SmbUefi.efi) ===
call build -p edk2-libc\AppPkg\AppPkg.dsc -m edk2-libc\AppPkg\Applications\BigOprom_Mario\Mario\SmbUefi.inf -a X64 -t VS2019 -b DEBUG
set RES2=%ERRORLEVEL%

echo === [3/3] Assemble flash image (OPmario.bin) ===
cd /d E:\UEFI\UEFIWorkspace\edk2-libc\AppPkg\Applications\BigOprom_Mario\tools
python MakeFlash_Mario.py --out OPmario.bin
set RES3=%ERRORLEVEL%

echo BUILD_RESULT_LOADER=%RES1% BUILD_RESULT_MARIO=%RES2% BUILD_RESULT_IMAGE=%RES3%
