# KDSKCPY Makefile
# Open Watcom V2 compiler flags
WATCOM=C:\PROGRA~1\WATCOM\BIN\wcl386

# Source files
SRC=\SRC\GEOMETRY.C \SRC\FILEFORMAT.C \SRC\VGACOPY.C \SRC\MAIN.C

# Object files
OBJ=\OBJ\GEOMETRY.OBJ \OBJ\FILEFORMAT.OBJ \OBJ\VGACOPY.OBJ \OBJ\MAIN.OBJ

# Build rule
all: \OBJ\KDSKCPY.EXE

\OBJ\KDSKCPY.EXE: $(OBJ)
	$(WATCOM) -bt=dos -ml -ox\OBJ\KDSKCPY.EXE $(OBJ)

# Compile rule
\OBJ\%.OBJ: \SRC\%.C
	$(WATCOM) -bt=dos -ml -ox\OBJ\%~.OBJ -c \SRC\%~.C

# Clean rule
clean:
	rmdir /s /q \OBJ
	if exist \OBJ\*.* del /q \OBJ\*.*
	rmdir /s /q \INCLUDE
	if exist \INCLUDE\*.* del /q \INCLUDE\*.*
