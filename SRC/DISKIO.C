#include <dos.h>
#include <sys/bios.h>

// BIOS Disk I/O
void disk_read(unsigned drive, unsigned sector, unsigned count, void *buffer) {
    union REGS regs;
    struct SREGS sregs;

    regs.h.ah = 0x42;
    regs.h.al = 0x01; // Read sectors
    regs.h.ch = (sector >> 8) & 0xFF;
    regs.h.cl = sector & 0xFF;
    regs.h.dh = drive;
    regs.h.bl = 0x00; // 512-byte sectors
    regs.x.dx = (unsigned)buffer;
    regs.x.cx = count;

    // Retry logic
    for (int i = 0; i < 3; i++) {
        int86(0x13, &regs, &regs);
        if (regs.h.ah == 0x00) break;
    }
}

// Adjust BIOS disk base table
void setup_disk_geometry(unsigned drive, unsigned sectors_per_track) {
    union REGS regs;
    struct SREGS sregs;

    regs.h.ah = 0x41; // Set diskette geometry
    regs.h.dl = drive;
    regs.x.bx = sectors_per_track;
    regs.x.cx = 0x01; // 1 head
    regs.x.dx = 0x02; // 2 sides
    int86(0x1E, &regs, &regs);
}