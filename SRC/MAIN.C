#include "kdskcpy.h"

static const GEOMETRY GEOMETRIES[] = {
    { "360 KB (5.25 DD)",  40, 2,  9,  368640UL },
    { "720 KB (3.5 DD)",   80, 2,  9,  737280UL },
    { "1.2 MB (5.25 HD)",  80, 2, 15, 1228800UL },
    { "1.44 MB (3.5 HD)",  80, 2, 18, 1474560UL },
    { "1.68 MB (DMF)",     80, 2, 21, 1720320UL }
};

/* DMA-sicheren Spur-Puffer auf volle Segmentgrenze normalisieren */
static u8 far *AllocDMABuffer(u16 size, u8 far **raw_ptr)
{
    u8 far *p;
    u32 phys;
    u16 seg;

    p = (u8 far *)_fmalloc((size_t)size * 2U + 16U);
    if (!p) {
        *raw_ptr = NULL;
        return NULL;
    }
    *raw_ptr = p;

    phys = ((u32)FP_SEG(p) << 4) + (u32)FP_OFF(p);
    seg = (u16)((phys + 15UL) >> 4);
    if (((((u32)seg << 4) & 0xFFFFUL) + (u32)size) > 0x10000UL) {
        seg += ((size + 15U) >> 4);
    }
    return (u8 far *)MK_FP(seg, 0x0000);
}

static int ReadDiskToXMS(u8 drive, u16 xms_handle, const GEOMETRY *geo, u8 far *track_buf)
{
    u16 cyl, head;
    u16 track_bytes;
    u32 offset;
    int err;

    track_bytes = geo->sectors * 512U;
    offset = 0UL;
    Disk_SetDMF(geo->sectors == 21);

    for (cyl = 0; cyl < geo->cylinders; cyl++) {
        for (head = 0; head < geo->heads; head++) {
            err = Disk_ReadTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors, track_buf);
            if (err != 0) {
                UI_UpdateTrack((u8)cyl, (u8)head, '!');
                return err;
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
    int err;

    track_bytes = geo->sectors * 512U;
    offset = 0UL;
    Disk_SetDMF(geo->sectors == 21);

    for (cyl = 0; cyl < geo->cylinders; cyl++) {
        for (head = 0; head < geo->heads; head++) {
            if (XMS_CopyFromXMS(track_buf, xms_handle, offset, (u32)track_bytes) != 0) {
                return -2;
            }
            err = Disk_WriteTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors, track_buf);
            if (err != 0) {
                UI_UpdateTrack((u8)cyl, (u8)head, '!');
                return err;
            }
            UI_UpdateTrack((u8)cyl, (u8)head, 'W');

            if (verify) {
                err = Disk_VerifyTrack(drive, (u8)cyl, (u8)head, (u8)geo->sectors);
                if (err != 0) {
                    UI_UpdateTrack((u8)cyl, (u8)head, '!');
                    return err;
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
    int res;
    u8 cur_drive;
    char fname[64];
    char status[80];

    xms_handle = 0;
    has_image = 0;
    cur_drive = 0;
    cur_geo = GEOMETRIES[3];
    strcpy(status, "Bereit (XMS aktiv, Laufwerk A:)");

    if (!XMS_Init()) {
        printf("FEHLER: Kein XMS-Treiber (HIMEM.SYS) gefunden!\n");
        return 1;
    }

    xms_handle = XMS_Alloc(2048);
    if (!xms_handle) {
        printf("FEHLER: Nicht genug XMS-Speicher frei (min. 2.0 MB)!\n");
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
        UI_DrawFrame(status);
        choice = UI_MainMenu(cur_drive);

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            cur_geo = GEOMETRIES[3];
            sprintf(status, "Lese Diskette %c: ins XMS...", (char)('A' + cur_drive));
            UI_DrawFrame(status);
            res = ReadDiskToXMS(cur_drive, xms_handle, &cur_geo, track_buf);
            if (res == 0) {
                has_image = 1;
                sprintf(status, "Diskette %c: erfolgreich ins XMS geladen!", (char)('A' + cur_drive));
            } else {
                sprintf(status, "Lesefehler auf %c: (BIOS Code 0x%02X) - Taste druecken...", (char)('A' + cur_drive), res);
                UI_DrawFrame(status);
                getch();
            }
        } else if (choice == 2) {
            if (!has_image) {
                strcpy(status, "Bitte zuerst Diskette einlesen [1] oder Image laden [4]!");
            } else {
                sprintf(status, "Schreibe auf Diskette %c:...", (char)('A' + cur_drive));
                UI_DrawFrame(status);
                res = WriteXMSToDisk(cur_drive, xms_handle, &cur_geo, track_buf, 1);
                if (res == 0) {
                    sprintf(status, "Diskette %c: erfolgreich geschrieben und geprueft!", (char)('A' + cur_drive));
                } else {
                    sprintf(status, "Schreibfehler auf %c: (BIOS Code 0x%02X) - Taste druecken...", (char)('A' + cur_drive), res);
                    UI_DrawFrame(status);
                    getch();
                }
            }
        } else if (choice == 3) {
            if (!has_image) {
                strcpy(status, "Kein Image im XMS zum Speichern vorhanden!");
            } else {
                UI_DrawFrame("Speichere BACKUP.M86...");
                res = Img_SaveMK86("BACKUP.M86", xms_handle, &cur_geo, "KLUTECH");
                if (res == 0) {
                    strcpy(status, "Gespeichert als BACKUP.M86 (inkl. Bootsektor & CRC32)!");
                } else {
                    sprintf(status, "Fehler beim Speichern von BACKUP.M86 (Code %d)", res);
                }
            }
        } else if (choice == 4) {
            printf("\nDateiname (z.B. BACKUP.M86 oder DISK.IMG): ");
            if (scanf("%63s", fname) == 1) {
                if (Img_LoadMK86(fname, xms_handle, &cur_geo) == 0 ||
                    Img_LoadRaw(fname, xms_handle, &cur_geo) == 0) {
                    has_image = 1;
                    sprintf(status, "Geladen: %s (%s)", fname, cur_geo.name);
                } else {
                    sprintf(status, "Fehler: %s nicht gefunden oder ungueltiges Format!", fname);
                }
            }
        } else if (choice == 5) {
            cur_drive = (cur_drive == 0) ? 1 : 0;
            sprintf(status, "Laufwerk %c: ausgewaehlt.", (char)('A' + cur_drive));
        } else if (choice == 10) {
            cur_drive = 0;
            strcpy(status, "Laufwerk A: ausgewaehlt.");
        } else if (choice == 11) {
            cur_drive = 1;
            strcpy(status, "Laufwerk B: ausgewaehlt.");
        }
    }

    _ffree(raw_buf);
    XMS_Free(xms_handle);
    return 0;
}
