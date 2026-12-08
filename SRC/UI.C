/* UI.C: VGA Text Mode Interface */
#include "kdskcpy.h"

// VGA Text Mode (80x25)
#define VGA_TEXT_MODE 0xB8000000

// VGACOPY Track Matrix
#define TRACKS 80
#define HEADS 2
#define SECTORS 18
#define SECTOR_SIZE 512

// Initialize VGA
void InitVGA() {
    // Set video mode to 80x25 text
    // ... (low-level BIOS calls)
}

// Draw menu
void DrawMenu() {
    uint16_t* video = (uint16_t*)VGA_TEXT_MODE;
    for (int i = 0; i < 25; i++) {
        for (int j = 0; j < 80; j++) {
            video[i*80 + j] = 0x70FF; // White on Black
        }
    }
    // ... (menu drawing logic)
}

// Handle keyboard input
void HandleInput() {
    // Read keyboard buffer
    // ... (keyboard handling logic)
    switch (key) {
        case '1': // Copy diskette
            // ... (copy logic)
            break;
        case '2': // Backup as MK86
            // ... (save logic)
            break;
        // ... (other menu options)
    }
}