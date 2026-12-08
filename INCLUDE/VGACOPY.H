# VGA Copy Definitions
#ifndef VGACOPY_H
#define VGACOPY_H

#include <dos.h>

// VGA text mode constants
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_COLOR_WHITE 0x0F
#define VGA_COLOR_BLACK 0x00
#define VGA_COLOR_RED 0xC4
#define VGA_COLOR_GREEN 0x22
#define VGA_COLOR_BLUE 0x1F

// VGA text mode buffer address
#define VGA_VIDEO_MEMORY 0xB8000

#endif // VGACOPY_H