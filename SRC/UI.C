#include "kdskcpy.h"

#define VGA_MEM ((u16 far *)MK_FP(0xB800, 0x0000))

static void VGA_PutChar(int x, int y, char ch, u8 attr)
{
    if (x >= 0 && x < 80 && y >= 0 && y < 25) {
        VGA_MEM[y * 80 + x] = ((u16)attr << 8) | (u8)ch;
    }
}

static void VGA_PutStr(int x, int y, const char *s, u8 attr)
{
    while (*s && x < 80) {
        VGA_PutChar(x++, y, *s++, attr);
    }
}

static void VGA_Clear(u8 attr)
{
    int i;
    u16 blank;
    blank = ((u16)attr << 8) | (u8)' ';
    for (i = 0; i < 80 * 25; i++) {
        VGA_MEM[i] = blank;
    }
}

static void VGA_SetCursorPos(int x, int y)
{
    union REGS r;
    r.h.ah = 0x02;
    r.h.bh = 0x00;
    r.h.dh = (u8)y;
    r.h.dl = (u8)x;
    int86(0x10, &r, &r);
}

static void VGA_SetCursorShape(int visible)
{
    union REGS r;
    r.h.ah = 0x01;
    r.h.ch = visible ? 0x06 : 0x20;
    r.h.cl = 0x07;
    int86(0x10, &r, &r);
}

void UI_InitVGA(void)
{
    union REGS r;
    r.x.ax = 0x0003;
    int86(0x10, &r, &r);
    VGA_Clear(0x17);
    VGA_SetCursorShape(0);
}

void UI_ExitVGA(void)
{
    union REGS r;
    r.x.ax = 0x0003;
    int86(0x10, &r, &r);
    VGA_Clear(0x07);
    VGA_SetCursorPos(0, 0);
    VGA_SetCursorShape(1);
}

void UI_DrawFrame(const char *status)
{
    int i;
    int t;
    char buf[81];

    VGA_Clear(0x17);

    /* Titelleiste */
    for (i = 0; i < 80; i++) {
        VGA_PutChar(i, 0, ' ', 0x70);
    }
    VGA_PutStr(2, 0, "KLUTECH DISK COPY v0.2612 (KDSKCPY) - (c) 2026 Otacon86 [XMS]", 0x70);

    /* Prozent-Leiste (0% bis 100% exakt ueber 80 Spalten verteilt) */
    VGA_PutStr(0, 2, "Fortschritt:   0%  (Spur 00/80)", 0x1E);
    VGA_PutStr(0, 4, "0%    10%     20%     30%     40%     50%     60%     70%     80%     90%   100%", 0x1B);

    for (t = 0; t < 80; t++) {
        VGA_PutChar(t, 5, '.', 0x17);
        VGA_PutChar(t, 6, '.', 0x17);
    }

    /* Legende */
    VGA_PutStr(0, 9, "Legende:  R = Gelesen   W = Geschrieben   V = Verify OK   ! = Sektorfehler", 0x17);

    /* Statuszeile */
    for (i = 0; i < 80; i++) {
        VGA_PutChar(i, 24, ' ', 0x70);
    }
    sprintf(buf, "Status: %s", status ? status : "Bereit");
    VGA_PutStr(2, 24, buf, 0x70);
}

void UI_UpdateTrack(u8 cyl, u8 head, char state)
{
    u8 attr;
    int pct;
    char pbuf[40];

    if (cyl >= 80 || head >= 2) {
        return;
    }

    if (state == 'R') {
        attr = 0x1A;
    } else if (state == 'W') {
        attr = 0x1B;
    } else if (state == 'V') {
        attr = 0x1F;
    } else if (state == '!') {
        attr = 0x4F;
    } else {
        attr = 0x17;
    }

    VGA_PutChar((int)cyl, 5 + (int)head, state, attr);

    /* Prozent-Anzeige oben live mitzaehlen (160 Halb-Spuren = 100%) */
    pct = (((int)cyl * 2 + (int)head + 1) * 100) / 160;
    sprintf(pbuf, "Fortschritt: %3d%%  (Spur %02d/80)", pct, (int)cyl + 1);
    VGA_PutStr(0, 2, pbuf, 0x1E);
}

int UI_MainMenu(u8 drive)
{
    int ch;
    char dch;
    char buf[80];

    dch = (char)('A' + drive);

    VGA_PutStr(2, 12, "=== HAUPTMENUE ===", 0x1F);
    sprintf(buf, "[1] Diskette %c: ins XMS-RAM einlesen", dch);
    VGA_PutStr(4, 14, buf, 0x17);
    sprintf(buf, "[2] XMS-Image auf Diskette %c: schreiben (+ Verify)", dch);
    VGA_PutStr(4, 15, buf, 0x17);
    VGA_PutStr(4, 16, "[3] XMS-Image in Datei speichern (.M86 / .IMG)", 0x17);
    VGA_PutStr(4, 17, "[4] Image-Datei (.M86 / .IMG / .IMA) ins XMS laden", 0x17);
    sprintf(buf, "[5] Laufwerk wechseln (Aktuell: %c:)", dch);
    VGA_PutStr(4, 18, buf, 0x1E);
    VGA_PutStr(4, 19, "[0] Beenden", 0x17);
    VGA_PutStr(2, 21, "Auswahl: ", 0x1E);

    for (;;) {
        ch = getch();
        if (ch == '0' || ch == 27) {
            return 0;
        }
        if (ch >= '1' && ch <= '5') {
            return ch - '0';
        }
        if (ch == 'a' || ch == 'A') {
            return 10;
        }
        if (ch == 'b' || ch == 'B') {
            return 11;
        }
    }
}

void UI_InputDialog(const char *title, const char *prompt, char *out_buf, int max_len)
{
    static u16 save_buf[640];
    int x0, y0, box_w, box_h;
    int r, c;
    int field_x, field_y, field_w;
    int len, start, i, ch;
    int title_len, title_x;
    u16 cell;

    if (!out_buf || max_len <= 0) {
        return;
    }

    box_w = 58;
    box_h = 9;
    x0 = (80 - box_w) / 2;
    y0 = (25 - box_h) / 2;
    field_x = x0 + 3;
    field_y = y0 + 4;
    field_w = box_w - 6;

    for (r = 0; r < box_h + 1; r++) {
        for (c = 0; c < box_w + 2; c++) {
            if ((y0 + r) < 25 && (x0 + c) < 80) {
                save_buf[r * (box_w + 2) + c] = VGA_MEM[(y0 + r) * 80 + (x0 + c)];
            }
        }
    }

    for (r = 1; r <= box_h; r++) {
        for (c = 0; c < 2; c++) {
            if ((y0 + r) < 25 && (x0 + box_w + c) < 80) {
                cell = VGA_MEM[(y0 + r) * 80 + (x0 + box_w + c)];
                VGA_MEM[(y0 + r) * 80 + (x0 + box_w + c)] = (cell & 0x00FFU) | 0x0800U;
            }
        }
    }
    for (c = 2; c < box_w + 2; c++) {
        if ((y0 + box_h) < 25 && (x0 + c) < 80) {
            cell = VGA_MEM[(y0 + box_h) * 80 + (x0 + c)];
            VGA_MEM[(y0 + box_h) * 80 + (x0 + c)] = (cell & 0x00FFU) | 0x0800U;
        }
    }

    for (r = 0; r < box_h; r++) {
        for (c = 0; c < box_w; c++) {
            VGA_PutChar(x0 + c, y0 + r, ' ', 0x70);
        }
    }
    VGA_PutChar(x0, y0, (char)0xC9, 0x7F);
    VGA_PutChar(x0 + box_w - 1, y0, (char)0xBB, 0x7F);
    VGA_PutChar(x0, y0 + box_h - 1, (char)0xC8, 0x7F);
    VGA_PutChar(x0 + box_w - 1, y0 + box_h - 1, (char)0xBC, 0x7F);
    for (c = 1; c < box_w - 1; c++) {
        VGA_PutChar(x0 + c, y0, (char)0xCD, 0x7F);
        VGA_PutChar(x0 + c, y0 + box_h - 1, (char)0xCD, 0x7F);
    }
    for (r = 1; r < box_h - 1; r++) {
        VGA_PutChar(x0, y0 + r, (char)0xBA, 0x7F);
        VGA_PutChar(x0 + box_w - 1, y0 + r, (char)0xBA, 0x7F);
    }

    if (title && title[0]) {
        title_len = (int)strlen(title);
        if (title_len > box_w - 6) {
            title_len = box_w - 6;
        }
        title_x = x0 + (box_w - title_len - 2) / 2;
        VGA_PutChar(title_x, y0, ' ', 0x7E);
        for (i = 0; i < title_len; i++) {
            VGA_PutChar(title_x + 1 + i, y0, title[i], 0x7E);
        }
        VGA_PutChar(title_x + 1 + title_len, y0, ' ', 0x7E);
    }

    if (prompt) {
        VGA_PutStr(field_x, y0 + 2, prompt, 0x70);
    }
    VGA_PutStr(field_x, y0 + 6, "[ENTER] Bestaetigen    [ESC] Abbrechen", 0x71);

    out_buf[max_len] = '\0';
    len = (int)strlen(out_buf);
    if (len > max_len) {
        len = max_len;
        out_buf[len] = '\0';
    }

    VGA_SetCursorShape(1);

    for (;;) {
        start = (len > field_w - 1) ? (len - (field_w - 1)) : 0;
        for (i = 0; i < field_w; i++) {
            if (start + i < len) {
                VGA_PutChar(field_x + i, field_y, out_buf[start + i], 0x1F);
            } else {
                VGA_PutChar(field_x + i, field_y, ' ', 0x1F);
            }
        }
        VGA_SetCursorPos(field_x + (len - start), field_y);

        ch = getch();
        if (ch == 0 || ch == 0xE0) {
            getch();
            continue;
        }
        if (ch == 13) {
            out_buf[len] = '\0';
            break;
        }
        if (ch == 27) {
            out_buf[0] = '\0';
            break;
        }
        if (ch == 8) {
            if (len > 0) {
                len--;
                out_buf[len] = '\0';
            }
            continue;
        }
        if (ch >= 32 && ch <= 126 && len < max_len) {
            out_buf[len++] = (char)ch;
            out_buf[len] = '\0';
        }
    }

    VGA_SetCursorShape(0);

    for (r = 0; r < box_h + 1; r++) {
        for (c = 0; c < box_w + 2; c++) {
            if ((y0 + r) < 25 && (x0 + c) < 80) {
                VGA_MEM[(y0 + r) * 80 + (x0 + c)] = save_buf[r * (box_w + 2) + c];
            }
        }
    }
}

void UI_ShowProgressBox(const char *title, const char *filename, int percent)
{
    int x0, y0, box_w, box_h;
    int r, c, i;
    int bar_w, filled;
    int title_len, title_x;
    char bar_str[60];
    char fn_buf[45];
    char pct_buf[10];

    box_w = 56;
    box_h = 7;
    x0 = (80 - box_w) / 2;
    y0 = (25 - box_h) / 2;

    if (percent < 0) {
        percent = 0;
    }
    if (percent > 100) {
        percent = 100;
    }

    for (r = 0; r < box_h; r++) {
        for (c = 0; c < box_w; c++) {
            VGA_PutChar(x0 + c, y0 + r, ' ', 0x70);
        }
    }
    VGA_PutChar(x0, y0, (char)0xC9, 0x7F);
    VGA_PutChar(x0 + box_w - 1, y0, (char)0xBB, 0x7F);
    VGA_PutChar(x0, y0 + box_h - 1, (char)0xC8, 0x7F);
    VGA_PutChar(x0 + box_w - 1, y0 + box_h - 1, (char)0xBC, 0x7F);
    for (c = 1; c < box_w - 1; c++) {
        VGA_PutChar(x0 + c, y0, (char)0xCD, 0x7F);
        VGA_PutChar(x0 + c, y0 + box_h - 1, (char)0xCD, 0x7F);
    }
    for (r = 1; r < box_h - 1; r++) {
        VGA_PutChar(x0, y0 + r, (char)0xBA, 0x7F);
        VGA_PutChar(x0 + box_w - 1, y0 + r, (char)0xBA, 0x7F);
    }

    if (title && title[0]) {
        title_len = (int)strlen(title);
        if (title_len > box_w - 6) {
            title_len = box_w - 6;
        }
        title_x = x0 + (box_w - title_len - 2) / 2;
        VGA_PutChar(title_x, y0, ' ', 0x7E);
        for (i = 0; i < title_len; i++) {
            VGA_PutChar(title_x + 1 + i, y0, title[i], 0x7E);
        }
        VGA_PutChar(title_x + 1 + title_len, y0, ' ', 0x7E);
    }

    if (filename && filename[0]) {
        strncpy(fn_buf, filename, 44);
        fn_buf[44] = '\0';
        sprintf(bar_str, "Datei: %-44s", fn_buf);
        VGA_PutStr(x0 + 3, y0 + 2, bar_str, 0x70);
    } else {
        VGA_PutStr(x0 + 3, y0 + 2, "Bitte warten...", 0x70);
    }

    bar_w = 36;
    filled = (percent * bar_w) / 100;
    VGA_PutChar(x0 + 3, y0 + 4, '[', 0x7F);
    for (i = 0; i < bar_w; i++) {
        if (i < filled) {
            VGA_PutChar(x0 + 4 + i, y0 + 4, '#', 0x1F);
        } else {
            VGA_PutChar(x0 + 4 + i, y0 + 4, '.', 0x78);
        }
    }
    VGA_PutChar(x0 + 4 + bar_w, y0 + 4, ']', 0x7F);

    sprintf(pct_buf, " %3d%%", percent);
    VGA_PutStr(x0 + 5 + bar_w, y0 + 4, pct_buf, 0x7E);
}


