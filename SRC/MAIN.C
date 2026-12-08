#include "kdskcpy.h"

/* Standard-Geometrien (360K bis 1.68M DMF) */
static const GEOMETRY GEOMETRIES[] = {
    { "360 KB (5.25 DD)",  40, 2,  9,  368640UL },
    { "720 KB (3.5 DD)",   80, 2,  9,  737280UL },
    { "1.2 MB (5.25 HD)",  80, 2, 15, 1228800UL },
    { "1.44 MB (3.5 HD)",  80, 2, 18, 1474560UL },
    { "1.68 MB (DMF)",     80, 2, 21, 1720320UL }
};

/* DMA-sicheren Spur-Puffer allokieren (darf keine 64KB-Grenze kreuzen) */
static u8 far *AllocDMABuffer(u16 size, u8 far **raw_ptr)
{
    u8 far *p;
    u32 phys;

    p = (u8 far *)_fmalloc((size_t)size * 2U);
    if (!p) {
        *raw_ptr = NULL;
        return NULL;
    }
    *raw_ptr = p;

    phys = ((u32)FP_SEG(p) << 4) + (u32)FP_OFF(p);
    if (((phys & 0xFFFFUL) + (u32)size) > 0x10000UL) {
        p = (u8 far *)MK_FP(FP_SEG(p) + ((size + 15U) >> 4), FP_OFF(p));
    }
    return p;
}

static int ReadDiskToXMS(u8 drive, u16 xms_handle, const GEOMETRY *geo, u8 far *track_buf)
{
    u16 cyl, head;
    u16 track_bytes;
    u32 offset;

    track_bytes = geo->sectors * 512U;
    offset = 0UL;
    Disk_SetDMF(geo->sectors == 21);

    for (cyl = 0; cyl < geo->cylinders; cyl++) {
        for (head = 0; head < geo->heads; head++) {
            if (Disk_ReadTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors, track_buf) != 0) {
                UI_UpdateTrack((u8)cyl, (u8)head, '!');
                return -1;
            }
            if (XMS_CopyToXMS(xms_handle, offset, track_buf, (u32)track_bytes) != 0) {
                return -2;
            }
            UI_UpdateTrack((u8)cyl, (u8)head, 'R');
            offset += (u32)track_bytes;
        }
    }
    return 0;
}

static int WriteXMSToDisk(u8 drive, u16 xms_handle, const GEOMETRY *geo, u8 far *track_buf, int verify)
{
    u16 cyl, head;
    u16 track_bytes;
    u32 offset;

    track_bytes = geo->sectors * 512U;
    offset = 0UL;
    Disk_SetDMF(geo->sectors == 21);

    for (cyl = 0; cyl < geo->cylinders; cyl++) {
        for (head = 0; head < geo->heads; head++) {
            if (XMS_CopyFromXMS(track_buf, xms_handle, offset, (u32)track_bytes) != 0) {
                return -2;
            }
            if (Disk_WriteTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors, track_buf) != 0) {
                UI_UpdateTrack((u8)cyl, (u8)head, '!');
                return -1;
            }
            UI_UpdateTrack((u8)cyl, (u8)head, 'W');

            if (verify) {
                if (Disk_VerifyTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors) != 0) {
                    UI_UpdateTrack((u8)cyl, (u8)head, '!');
                    return -3;
                }
                UI_UpdateTrack((u8)cyl, (u8)head, 'V');
            }
            offset += (u32)track_bytes;
        }
    }
    return 0;
}

int main(void)
{
    u16 xms_handle;
    u8 far *raw_buf;
    u8 far *track_buf;
    GEOMETRY cur_geo;
    int choice;
    int has_image;
    char fname[64];

    xms_handle = 0;
    has_image = 0;
    cur_geo = GEOMETRIES[3]; /* Standard: 1.44 MB */

    if (!XMS_Init()) {
        printf("FEHLER: Kein XMS-Treiber (HIMEM.SYS) gefunden!\n");
        return 1;
    }

    xms_handle = XMS_Alloc(1728); /* Platz bis 1.68 MB DMF */
    if (!xms_handle) {
        printf("FEHLER: Nicht genug XMS-Speicher frei (min. 1.7 MB)!\n");
        return 1;
    }

    track_buf = AllocDMABuffer(21U * 512U, &raw_buf);
    if (!track_buf) {
        XMS_Free(xms_handle);
        printf("FEHLER: Zu wenig konventioneller RAM fuer DMA-Puffer!\n");
        return 1;
    }

    UI_InitVGA();

    for (;;) {
        UI_DrawFrame(has_image ? "Image im XMS bereit" : "Kein Image im Speicher");
        choice = UI_MainMenu();

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            /* Diskette A: ins XMS lesen */
            cur_geo = GEOMETRIES[3];
            UI_DrawFrame("Lese Diskette A: ins XMS...");
            if (ReadDiskToXMS(0, xms_handle, &cur_geo, track_buf) == 0) {
                has_image = 1;
            }
        } else if (choice == 2 && has_image) {
            /* XMS auf Diskette A: schreiben + Verify */
            UI_DrawFrame("Schreibe auf Diskette A:...");
            WriteXMSToDisk(0, xms_handle, &cur_geo, track_buf, 1);
        } else if (choice == 3 && has_image) {
            /* Als BACKUP.MK86 speichern */
            UI_DrawFrame("Speichere BACKUP.MK86...");
            Img_SaveMK86("BACKUP.MK86", xms_handle, &cur_geo, "KLUTECH");
        } else if (choice == 4) {
            /* Datei (.MK86 / .IMG / .IMA) laden */
            printf("\nDateiname (z.B. BACKUP.MK86 oder DISK.IMG): ");
            if (scanf("%63s", fname) == 1) {
                if (Img_LoadMK86(fname, xms_handle, &cur_geo) == 0 ||
                    Img_LoadRaw(fname, xms_handle, &cur_geo) == 0) {
                    has_image = 1;
                }
            }
        }
    }

    _ffree(raw_buf);
    XMS_Free(xms_handle);
    return 0;
}
