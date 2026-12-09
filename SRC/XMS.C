#include "kdskcpy.h"

#pragma pack(push, 1)
typedef struct {
    u32 length;
    u16 src_handle;
    u32 src_offset;
    u16 dst_handle;
    u32 dst_offset;
} XMS_MOVE;
#pragma pack(pop)

static void (far *xms_entry)(void) = NULL;
static XMS_MOVE xms_pkt;

/* Interner Helfer: ruft den XMS-Treiber (HIMEM.SYS) direkt auf */
static u16 XMS_Call(u8 func, u16 dx_val, void far *ds_si_ptr, u16 *out_dx)
{
    u16 res_ax;
    u16 res_dx;
    u16 seg_ds;
    u16 off_si;
    u16 entry_seg;
    u16 entry_off;

    res_ax = (u16)func << 8;
    res_dx = dx_val;
    seg_ds = ds_si_ptr ? FP_SEG(ds_si_ptr) : 0;
    off_si = ds_si_ptr ? FP_OFF(ds_si_ptr) : 0;
    entry_seg = FP_SEG(xms_entry);
    entry_off = FP_OFF(xms_entry);

    _asm {
        push ds
        push di
        push si
        push bp

        mov ax, res_ax
        mov dx, res_dx
        mov si, off_si
        mov bx, seg_ds

        push entry_seg
        push entry_off
        mov bp, sp

        cmp bx, 0
        je  no_ds
        mov ds, bx
    no_ds:
        call dword ptr ss:[bp]

        add sp, 4
        pop bp
        pop si
        pop di
        pop ds

        mov res_ax, ax
        mov res_dx, dx
    }

    if (out_dx) {
        *out_dx = res_dx;
    }
    return res_ax;
}

int XMS_Init(void)
{
    union REGS r;
    struct SREGS sr;

    r.x.ax = 0x4300;
    int86(0x2F, &r, &r);
    if (r.h.al != 0x80) {
        return 0;
    }

    segread(&sr);
    r.x.ax = 0x4310;
    int86x(0x2F, &r, &r, &sr);
    xms_entry = (void (far *)(void))MK_FP(sr.es, r.x.bx);
    return 1;
}

u16 XMS_Alloc(u16 kb)
{
    u16 handle;
    if (!xms_entry) {
        return 0;
    }
    handle = 0;
    if (XMS_Call(0x09, kb, NULL, &handle) != 1) {
        return 0;
    }
    return handle;
}

void XMS_Free(u16 handle)
{
    if (xms_entry && handle) {
        XMS_Call(0x0A, handle, NULL, NULL);
    }
}

int XMS_CopyToXMS(u16 handle, u32 offset, const void far *src, u32 len)
{
    if (!xms_entry || !handle) {
        return -1;
    }
    xms_pkt.length     = len;
    xms_pkt.src_handle = 0;
    xms_pkt.src_offset = ((u32)FP_SEG(src) << 16) | (u32)FP_OFF(src);
    xms_pkt.dst_handle = handle;
    xms_pkt.dst_offset = offset;

    return (XMS_Call(0x0B, 0, &xms_pkt, NULL) == 1) ? 0 : -1;
}

int XMS_CopyFromXMS(void far *dst, u16 handle, u32 offset, u32 len)
{
    if (!xms_entry || !handle) {
        return -1;
    }
    xms_pkt.length     = len;
    xms_pkt.src_handle = handle;
    xms_pkt.src_offset = offset;
    xms_pkt.dst_handle = 0;
    xms_pkt.dst_offset = ((u32)FP_SEG(dst) << 16) | (u32)FP_OFF(dst);

    return (XMS_Call(0x0B, 0, &xms_pkt, NULL) == 1) ? 0 : -1;
}
