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

static char ToUpperCh(char c)
{
    if (c >= 'a' && c <= 'z') {
        return (char)(c - ('a' - 'A'));
    }
    return c;
}

static int EndsWithICase(const char *str, const char *suffix)
{
    size_t slen, xlen, i;

    slen = strlen(str);
    xlen = strlen(suffix);
    if (slen < xlen) {
        return 0;
    }
    for (i = 0; i < xlen; i++) {
        if (ToUpperCh(str[slen - xlen + i]) != ToUpperCh(suffix[i])) {
            return 0;
        }
    }
    return 1;
}

static void EnsureM86Extension(char *fname, int buf_size)
{
    int i, last_sep, has_dot, len;

    len = (int)strlen(fname);
    last_sep = -1;
    has_dot = 0;

    for (i = 0; i < len; i++) {
        if (fname[i] == '\\' || fname[i] == '/' || fname[i] == ':') {
            last_sep = i;
        }
    }
    for (i = last_sep + 1; i < len; i++) {
        if (fname[i] == '.') {
            has_dot = 1;
            break;
        }
    }
    if (!has_dot && (len + 4) < buf_size) {
        strcat(fname, ".M86");
    }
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
    char label[12];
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
                fname[0] = '\0';
                UI_InputDialog("Image speichern", "Pfad/Dateiname (ohne Endung = .M86):", fname, 59);
                if (fname[0] == '\0') {
                    strcpy(status, "Speichern abgebrochen.");
                } else {
                    EnsureM86Extension(fname, (int)sizeof(fname));
                    if (EndsWithICase(fname, ".IMG") || EndsWithICase(fname, ".IMA")) {
                        sprintf(status, "Speichere Raw-Image %s...", fname);
                        UI_DrawFrame(status);
                        res = Img_SaveRaw(fname, xms_handle, &cur_geo);
                        if (res == 0) {
                            sprintf(status, "Gespeichert als %s (Raw-Image)!", fname);
                        } else {
                            sprintf(status, "Fehler beim Speichern von %s (Code %d)", fname, res);
                        }
                    } else {
                        strcpy(label, "KLUTECH");
                        UI_InputDialog("Disketten-Label", "Bezeichnung (max. 11 Zeichen):", label, 11);
                        sprintf(status, "Speichere %s...", fname);
                        UI_DrawFrame(status);
                        res = Img_SaveMK86(fname, xms_handle, &cur_geo, label);
                        if (res == 0) {
                            sprintf(status, "Gespeichert als %s (MK86, CRC32)!", fname);
                        } else {
                            sprintf(status, "Fehler beim Speichern von %s (Code %d)", fname, res);
                        }
                    }
                }
            }
        } else if (choice == 4) {
            fname[0] = '\0';
            UI_InputDialog("Image laden", "Pfad/Dateiname (.M86 / .IMG / .IMA):", fname, 59);
            if (fname[0] == '\0') {
                strcpy(status, "Laden abgebrochen.");
            } else {
                sprintf(status, "Lade %s...", fname);
                UI_DrawFrame(status);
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
    UI_ExitVGA();
    return 0;
}
