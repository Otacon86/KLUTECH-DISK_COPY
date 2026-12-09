#include "kdskcpy.h"

static u8 far *orig_dbt = NULL;
static u8 dmf_dbt[11];

static void Disk_Reset(u8 drive)
{
    union REGS r;
    r.h.ah = 0x00;
    r.h.dl = drive;
    int86(0x13, &r, &r);
}

void Disk_SetDMF(int enable)
{
    u8 far * far *vec1e;
    int i;

    vec1e = (u8 far * far *)MK_FP(0x0000, 0x001E * 4);

    if (enable) {
        if (!orig_dbt) {
            orig_dbt = *vec1e;
            for (i = 0; i < 11; i++) {
                dmf_dbt[i] = orig_dbt[i];
            }
            dmf_dbt[4] = 21;
            dmf_dbt[7] = 0x1C;
            *vec1e = (u8 far *)dmf_dbt;
        }
    } else {
        if (orig_dbt) {
            *vec1e = orig_dbt;
            orig_dbt = NULL;
        }
    }
}

static int Disk_SingleSector(u8 func, u8 drive, u8 cyl, u8 head, u8 sec, void far *buf)
{
    union REGS r;
    struct SREGS sr;
    int retry;

    for (retry = 0; retry < 3; retry++) {
        segread(&sr);
        r.h.ah = func;
        r.h.al = 1;
        r.h.ch = cyl;
        r.h.cl = sec;
        r.h.dh = head;
        r.h.dl = drive;
        sr.es  = FP_SEG(buf);
        r.x.bx = FP_OFF(buf);

        int86x(0x13, &r, &r, &sr);
        if (r.h.ah == 0x00) {
            return 0;
        }
        Disk_Reset(drive);
    }
    return (int)r.h.ah;
}

static int Disk_BIOSOp(u8 func, u8 drive, u8 cyl, u8 head, u8 sectors, void far *buf)
{
    union REGS r;
    struct SREGS sr;
    int retry;
    u8 s;
    u8 far *p;

    /* 1. Versuch: komplette Spur auf einmal */
    for (retry = 0; retry < 2; retry++) {
        segread(&sr);
        r.h.ah = func;
        r.h.al = sectors;
        r.h.ch = cyl;
        r.h.cl = 1;
        r.h.dh = head;
        r.h.dl = drive;
        sr.es  = FP_SEG(buf);
        r.x.bx = FP_OFF(buf);

        int86x(0x13, &r, &r, &sr);
        if (r.h.ah == 0x00) {
            return 0;
        }
        Disk_Reset(drive);
    }

    /* 2. Fallback: Sektor fuer Sektor (ideal fuer DOSBox / 86Box / schwache Disketten) */
    p = (u8 far *)buf;
    for (s = 1; s <= sectors; s++) {
        int err;
        err = Disk_SingleSector(func, drive, cyl, head, s, p);
        if (err != 0) {
            return err;
        }
        if (p) {
            p += 512;
        }
    }
    return 0;
}

int Disk_ReadTrack(u8 drive, u8 cyl, u8 head, u8 sectors, void far *buf)
{
    return Disk_BIOSOp(0x02, drive, cyl, head, sectors, buf);
}

int Disk_WriteTrack(u8 drive, u8 cyl, u8 head, u8 sectors, const void far *buf)
{
    return Disk_BIOSOp(0x03, drive, cyl, head, sectors, (void far *)buf);
}

int Disk_VerifyTrack(u8 drive, u8 cyl, u8 head, u8 sectors)
{
    return Disk_BIOSOp(0x04, drive, cyl, head, sectors, NULL);
}
