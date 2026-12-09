#include "kdskcpy.h"

#define VGA_MEM ((u16 far *)MK_FP(0xB800, 0x0000))

static void VGA_PutChar(int x, int y, char ch, u8 attr) {
    if (x >= 0 && x < 80 && y >= 0 && y < 25) VGA_MEM[y * 80 + x] = ((u16)attr << 8) | (u8)ch;
}
static void VGA_PutStr(int x, int y, const char *s, u8 attr) {
    while (*s && x < 80) VGA_PutChar(x++, y, *s++, attr);
}
static void VGA_Clear(u8 attr) {
    int i; u16 blank = ((u16)attr << 8) | (u8)' ';
    for (i = 0; i < 80 * 25; i++) VGA_MEM[i] = blank;
}
static void VGA_SetCursorPos(int x, int y) {
    union REGS r; r.h.ah = 0x02; r.h.bh = 0x00; r.h.dh = (u8)y; r.h.dl = (u8)x; int86(0x10, &r, &r);
}
static void VGA_SetCursorShape(int v) {
    union REGS r; r.h.ah = 0x01; r.h.ch = (u8)(v ? 0x06 : 0x20); r.h.cl = 0x07; int86(0x10, &r, &r);
}
void UI_InitVGA(void) { union REGS r; r.x.ax = 0x0003; int86(0x10, &r, &r); VGA_Clear(0x17); VGA_SetCursorShape(0); }
void UI_ExitVGA(void) { union REGS r; r.x.ax = 0x0003; int86(0x10, &r, &r); VGA_Clear(0x07); VGA_SetCursorPos(0, 0); VGA_SetCursorShape(1); }

void UI_DrawFrame(const char *status) {
    int i, x, len; char buf[81];
    const char *title = "KLUTECH DISK COPY v0.2612 (KDSKCPY) - (c) 2026 Otacon86 [XMS]";
    const char *legend = "Legende: R = Gelesen  W = Geschrieben  V = Verify OK  ! = Fehler";
    VGA_Clear(0x17);
    for (i = 0; i < 80; i++) VGA_PutChar(i, 0, ' ', 0x70);
    len = (int)strlen(title); x = (80 - len) / 2; VGA_PutStr(x, 0, title, 0x70);
    VGA_PutStr(16, 2, "Fortschritt:   0%  (Spur 00/80)", 0x1E);
    VGA_PutStr(16, 4, "0%     20%     40%     50%     60%     80%    100%", 0x1B);
    VGA_PutChar(16, 5, (char)0xDA, 0x1B); VGA_PutChar(65, 5, (char)0xBF, 0x1B);
    VGA_PutChar(16, 6, (char)0xC0, 0x1B); VGA_PutChar(65, 6, (char)0xD9, 0x1B);
    for(i = 17; i < 65; i++) { VGA_PutChar(i, 5, (char)0xC4, 0x1B); VGA_PutChar(i, 6, (char)0xC4, 0x1B); }
    VGA_PutStr(12, 5, "H0:", 0x1B); VGA_PutStr(12, 6, "H1:", 0x1B);
    len = (int)strlen(legend); x = (80 - len) / 2; VGA_PutStr(x, 9, legend, 0x17);
    for (i = 0; i < 80; i++) VGA_PutChar(i, 24, ' ', 0x70);
    sprintf(buf, "Status: %s", status ? status : "Bereit"); VGA_PutStr(2, 24, buf, 0x70);
}

void UI_UpdateTrack(u8 cyl, u8 head, char state) {
    u8 attr; int pct, sx; char pbuf[40];
    if (cyl >= 80 || head >= 2) return;
    switch(state) { case 'R': attr = 0x1A; break; case 'W': attr = 0x1B; break; case 'V': attr = 0x1F; break; case '!': attr = 0x4F; break; default: attr = 0x17; break; }
    sx = 17 + (((int)cyl * 47) / 79); VGA_PutChar(sx, 5 + (int)head, state, attr);
    pct = (((int)cyl * 2 + (int)head + 1) * 100) / 160;
    sprintf(pbuf, "Fortschritt: %3d%%  (Spur %02d/80)", pct, (int)cyl + 1); VGA_PutStr(16, 2, pbuf, 0x1E);
}

int UI_MainMenu(u8 drive) {
    int ch, x = 15, y = 12; char buf[80], dch = (char)('A' + drive);
    VGA_PutStr((80 - 14) / 2, y, "[ HAUPTMENUE ]", 0x3F);
    sprintf(buf, "[1] Diskette %c: ins XMS-RAM einlesen", dch); VGA_PutStr(x, y + 2, buf, 0x17);
    sprintf(buf, "[2] XMS-Image auf Diskette %c: schreiben (+ Verify)", dch); VGA_PutStr(x, y + 3, buf, 0x17);
    VGA_PutStr(x, y + 4, "[3] XMS-Image in Datei speichern (.M86 / .IMG)", 0x17);
    VGA_PutStr(x, y + 5, "[4] Image-Datei (.M86 / .IMG / .IMA) ins XMS laden", 0x17);
    sprintf(buf, "[5] Laufwerk wechseln (Aktuell: %c:)", dch); VGA_PutStr(x, y + 6, buf, 0x1E);
    VGA_PutStr(x, y + 7, "[0] Beenden", 0x17); VGA_PutStr(x, y + 9, "Auswahl: ", 0x1E);
    for (;;) {
        ch = getch(); if (ch == '0' || ch == 27) return 0;
        if (ch >= '1' && ch <= '5') return ch - '0';
        if (ch == 'a' || ch == 'A') return 10; if (ch == 'b' || ch == 'B') return 11;
    }
}

void UI_ShowProgressBox(const char *t, const char *fn, int p) {
    int x0=12, y0=9, w=56, h=7, r, c, i, filled; char buf[60];
    for (r = 0; r < h; r++) for (c = 0; c < w; c++) VGA_PutChar(x0+c, y0+r, ' ', 0x70);
    VGA_PutChar(x0, y0, (char)0xC9, 0x7F); VGA_PutChar(x0+w-1, y0, (char)0xBB, 0x7F);
    VGA_PutChar(x0, y0+h-1, (char)0xC8, 0x7F); VGA_PutChar(x0+w-1, y0+h-1, (char)0xBC, 0x7F);
    for (c = 1; c < w-1; c++) { VGA_PutChar(x0+c, y0, (char)0xCD, 0x7F); VGA_PutChar(x0+c, y0+h-1, (char)0xCD, 0x7F); }
    for (r = 1; r < h-1; r++) { VGA_PutChar(x0, y0+r, (char)0xBA, 0x7F); VGA_PutChar(x0+w-1, y0+r, (char)0xBA, 0x7F); }
    if (t) { int tx = x0 + (w - (int)strlen(t) - 2)/2; VGA_PutChar(tx, y0, ' ', 0x7E); VGA_PutStr(tx+1, y0, t, 0x7E); VGA_PutChar(tx+1+(int)strlen(t), y0, ' ', 0x7E); }
    if (fn) { sprintf(buf, "Datei: %-.44s", fn); VGA_PutStr(x0+3, y0+2, buf, 0x70); }
    filled = (p * 36) / 100; VGA_PutChar(x0+3, y0+4, '[', 0x7F);
    for (i=0; i<36; i++) VGA_PutChar(x0+4+i, y0+4, (char)(i<filled?0xDB:0xB0), (u8)(i<filled?0x1F:0x78));
    VGA_PutChar(x0+40, y0+4, ']', 0x7F); sprintf(buf, "%3d%%", p); VGA_PutStr(x0+42, y0+4, buf, 0x7E);
}

void UI_InputDialog(const char *t, const char *p, char *b, int m) {
    int x0=11, y0=8, w=58, h=9, r, c, i, len, start, ch, fx=x0+3, fy=y0+4, fw=w-6;
    for (r=0; r<h; r++) for (c=0; c<w; c++) VGA_PutChar(x0+c, y0+r, ' ', 0x70);
    VGA_PutChar(x0, y0, (char)0xC9, 0x7F); VGA_PutChar(x0+w-1, y0, (char)0xBB, 0x7F);
    for (c=1; c<w-1; c++) VGA_PutChar(x0+c, y0, (char)0xCD, 0x7F);
    if (t) { int tx=x0+(w-(int)strlen(t)-2)/2; VGA_PutStr(tx+1, y0, t, 0x7E); }
    if (p) VGA_PutStr(fx, y0+2, p, 0x70); VGA_PutStr(fx, y0+6, "[ENTER] OK  [ESC] Abbrechen", 0x71);
    b[m]='\0'; len=(int)strlen(b); VGA_SetCursorShape(1);
    for(;;) {
        start = (len > fw-1) ? (len-(fw-1)) : 0;
        for (i=0; i<fw; i++) VGA_PutChar(fx+i, fy, (char)(start+i < len ? b[start+i] : ' '), 0x1F);
        VGA_SetCursorPos(fx+(len-start), fy); ch=getch();
        if (ch==13) { b[len]='\0'; break; } if (ch==27) { b[0]='\0'; break; }
        if (ch==8 && len>0) b[--len]='\0';
        else if (ch>=32 && ch<=126 && len<m) { b[len++]= (char)ch; b[len]='\0'; }
    } VGA_SetCursorShape(0);
}
