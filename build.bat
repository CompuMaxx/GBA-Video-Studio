@echo off
echo Building GBA ROM...
C:\devkitPro\msys2\msys2_shell.cmd -defterm -no-start -mingw32 -c "cd 'D:/GitHub/GBA_Video_Encoder' && export DEVKITPRO=/opt/devkitpro && export DEVKITARM=/opt/devkitpro/devkitARM && make"
exit /b %ERRORLEVEL%
