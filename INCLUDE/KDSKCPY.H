#ifndef KDSKCPY_H
#define KDSKCPY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <dos.h>
#include <i86.h>
#include <bios.h>
#include <conio.h>

typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;

typedef struct {
    const char *name;
    u16 cylinders;
    u16 heads;
    u16 sectors;
    u32 total_bytes;
} GEOMETRY;

#pragma pack(push, 1)
typedef struct {
    char magic[4];      /* "MK86" */
    u16  version;       /* 0x0100 */
    u8   media_type;
    u8   cylinders;
    u8   heads;
    u8   sectors;
    u16  sector_size;   /* 512 */
    u32  data_crc32;
    char label[12];
    u8   reserved[4];
} MK86_HEADER;
#pragma pack(pop)

/* XMS.C */
int  XMS_Init(void);
u16  XMS_Alloc(u16 kb);
void XMS_Free(u16 handle);
int  XMS_CopyToXMS(u16 handle, u32 offset, const void far *src, u32 len);
int  XMS_CopyFromXMS(void far *dst, u16 handle, u32 offset, u32 len);

/* DISKIO.C */
int  Disk_ReadTrack(u8 drive, u8 cyl, u8 head, u8 sectors, void far *buf);
int  Disk_WriteTrack(u8 drive, u8 cyl, u8 head, u8 sectors, const void far *buf);
int  Disk_VerifyTrack(u8 drive, u8 cyl, u8 head, u8 sectors);
void Disk_SetDMF(int enable);

/* IMGFMT.C */
const GEOMETRY *Img_DetectBySize(u32 size);
int  Img_SaveMK86(const char *filename, u16 xms_handle, const GEOMETRY *geo, const char *label);
int  Img_LoadMK86(const char *filename, u16 xms_handle, GEOMETRY *geo);
int  Img_SaveRaw(const char *filename, u16 xms_handle, const GEOMETRY *geo);
int  Img_LoadRaw(const char *filename, u16 xms_handle, GEOMETRY *geo);

/* UI.C */
void UI_InitVGA(void);
void UI_ExitVGA(void);
void UI_DrawFrame(const char *status);
void UI_UpdateTrack(u8 cyl, u8 head, char state);
int  UI_MainMenu(u8 drive);
void UI_InputDialog(const char *title, const char *prompt, char *out_buf, int max_len);
void UI_ShowProgressBox(const char *title, const char *filename, int percent);

#endif



