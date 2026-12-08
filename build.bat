@echo off

if not exist OBJ mkdir OBJ
if not exist BIN mkdir BIN

wmake -f KDSKCPY.MAK -b BIN\KDSKCPY.EXE

if not exist OBJ mkdir OBJ
if not exist BIN mkdir BIN

wmake -f KDSKCPY.MAK -b BIN\KDSKCPY.EXE

if not exist OBJ mkdir OBJ
if not exist BIN mkdir BIN

wmake -f KDSKCPY.MAK -b BIN\KDSKCPY.EXE

if not exist OBJ mkdir OBJ
if not exist BIN mkdir BIN

wmake -f KDSKCPY.MAK -b BIN\KDSKCPY.EXE
SET WATCOM=d:\watcom
SET PATH=%WATCOM%\binnt64;%WATCOM%\binnt;%PATH%
SET INCLUDE=%WATCOM%\h;INCLUDE
wmake -f KDSKCPY.MAK /think