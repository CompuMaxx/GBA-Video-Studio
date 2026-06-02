@echo off
echo Building GBA ROM...

set "BAT_DIR=%~dp0"
set "BAT_DIR=%BAT_DIR:~0,-1%"
set "BAT_DIR_UNIX=%BAT_DIR:\=/%"
set "DRIVE=%BAT_DIR_UNIX:~0,1%"
set "PATH_REST=%BAT_DIR_UNIX:~2%"
set "UNIX_PATH=/%DRIVE%%PATH_REST%"

C:\devkitPro\msys2\msys2_shell.cmd -defterm -no-start -mingw32 -c "cd '%UNIX_PATH%' && export DEVKITPRO=/opt/devkitpro && export DEVKITARM=/opt/devkitpro/devkitARM && make"

exit /b %ERRORLEVEL%
