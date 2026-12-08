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

void UI_InitVGA(void)
{
    union REGS r;
    r.x.ax = 0x0003;
    int86(0x10, &r, &r);
    VGA_Clear(0x17);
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
    VGA_PutStr(0, 4, "0%     10%     20%     30%     40%     50%     60%     70%     80%     90%  100%", 0x1B);

    for (t = 0; t < 80; t++) {
        VGA_PutChar(t, 5, '.', 0x17);
        VGA_PutChar(t, 6, '.', 0x17);
    }
    VGA_PutStr(0, 7, "Zeile 1 = Seite 0 (Head 0)   |   Zeile 2 = Seite 1 (Head 1)", 0x13);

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

int UI_MainMenu(void)
{
    int ch;

    VGA_PutStr(2, 12, "=== HAUPTMENUE ===", 0x1F);
    VGA_PutStr(4, 14, "[1] Diskette A: ins XMS-RAM einlesen", 0x17);
    VGA_PutStr(4, 15, "[2] XMS-Image auf Diskette A: schreiben (+ Verify)", 0x17);
    VGA_PutStr(4, 16, "[3] XMS-Image als BACKUP.MK86 speichern", 0x17);
    VGA_PutStr(4, 17, "[4] Image-Datei (.MK86 / .IMG / .IMA) ins XMS laden", 0x17);
    VGA_PutStr(4, 18, "[0] Beenden", 0x17);
    VGA_PutStr(2, 20, "Auswahl: ", 0x1E);

    for (;;) {
        ch = getch();
        if (ch == '0' || ch == 27) {
            return 0;
        }
        if (ch >= '1' && ch <= '4') {
            return ch - '0';
        }
    }
}