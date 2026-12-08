@echo off
SET WATCOM=d:\watcom
SET PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%PATH%
SET INCLUDE=%WATCOM%\h;INCLUDE
if not exist OBJ mkdir OBJ
if not exist BIN mkdir BIN
wmake -f KDSKCPY.MAK