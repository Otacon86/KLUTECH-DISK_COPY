#include <dos.h>
#include <sys/bios.h>

// XMS Memory Management
void init_xms(void) {
    union REGS regs;
    struct SREGS sregs;

    // Check XMS support
    regs.h.ah = 0x4F;
    regs.h.al = 0x01;
    int86(0x2F, &regs, &regs);

    if (regs.h.al != 0x00) {
        // XMS available
        regs.h.ah = 0x4F;
        regs.h.al = 0x02;
        regs.x.dx = 0x1000; // Request 4KB
        int86(0x2F, &regs, &regs);

        // Reserve memory
        regs.h.ah = 0x4F;
        regs.h.al = 0x03;
        regs.x.dx = 0x1000;
        regs.x.si = 0x1000;
        int86(0x2F, &regs, &regs);
    }
}

// Memory copy between conventional and XMS
void copy_xms_memory(void *src, void *dst, unsigned size) {
    union REGS regs;
    struct SREGS sregs;

    regs.x.dx = (unsigned)src;
    regs.x.si = (unsigned)dst;
    regs.x.cx = size;
    regs.h.ah = 0x4F;
    regs.h.al = 0x04;
    int86(0x2F, &regs, &regs);
}