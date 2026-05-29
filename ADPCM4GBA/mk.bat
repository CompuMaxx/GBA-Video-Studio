@echo off

set PATH=%PATH%;C:\devkitPro\devkitARM\bin

echo === assets ===
tools\wav28ad.exe sample\chordbasic.wav sample\demo1.8ad
if errorlevel 1 goto end
tools\gbfs.exe ad.gbfs text.chr sample\demo1.8ad
if errorlevel 1 goto end
tools\bin2h.exe text.chr > chr.h
if errorlevel 1 goto end

echo === code ===
arm-none-eabi-gcc -Wall -O2 -marm -mthumb-interwork -c isr.c -o isr.o
if errorlevel 1 goto end
arm-none-eabi-gcc -Wall -O2 -marm -mthumb-interwork -c playad.iwram.c -o playad.iwram.o
if errorlevel 1 goto end
arm-none-eabi-gcc -Wall -O2 -mthumb -mthumb-interwork -c playad.c -o playad.o -DDEMO -I.
if errorlevel 1 goto end
arm-none-eabi-gcc -Wall -O2 -mthumb -mthumb-interwork -c libgbfs.c -o libgbfs.o
if errorlevel 1 goto end

arm-none-eabi-gcc -specs=gba.specs -mthumb -mthumb-interwork -o 1.elf isr.o playad.iwram.o playad.o libgbfs.o
if errorlevel 1 goto end
arm-none-eabi-objcopy -O binary 1.elf 1.bin
if errorlevel 1 goto end

tools\gbafix.exe -tADPCM_DEMO 1.bin
if errorlevel 1 goto end
tools\padbin.exe 256 1.bin
if errorlevel 1 goto end
copy /b 1.bin+ad.gbfs playad.gba
if errorlevel 1 goto end

echo === done ===
start playad.gba
goto :eof

:end
echo === error ===
pause
