#include "kdskcpy.h"

#define IO_CHUNK 4096U

static u32 crc_table[256];
static int crc_ready = 0;

static void InitCRC32(void)
{
    u32 c;
    u16 n, k;

    if (crc_ready) {
        return;
    }
    for (n = 0; n < 256; n++) {
        c = (u32)n;
        for (k = 0; k < 8; k++) {
            if (c & 1UL) {
                c = 0xEDB88320UL ^ (c >> 1);
            } else {
                c = c >> 1;
            }
        }
        crc_table[n] = c;
    }
    crc_ready = 1;
}

static u32 UpdateCRC32(u32 crc, const u8 *buf, u16 len)
{
    u16 i;
    InitCRC32();
    for (i = 0; i < len; i++) {
        crc = crc_table[(crc ^ buf[i]) & 0xFFU] ^ (crc >> 8);
    }
    return crc;
}

const GEOMETRY *Img_DetectBySize(u32 size)
{
    static const GEOMETRY table[] = {
        { "360 KB (5.25 DD)",  40, 2,  9,  368640UL },
        { "720 KB (3.5 DD)",   80, 2,  9,  737280UL },
        { "1.2 MB (5.25 HD)",  80, 2, 15, 1228800UL },
        { "1.44 MB (3.5 HD)",  80, 2, 18, 1474560UL },
        { "1.68 MB (DMF)",     80, 2, 21, 1720320UL }
    };
    int i;

    for (i = 0; i < 5; i++) {
        if (table[i].total_bytes == size) {
            return &table[i];
        }
    }
    return NULL;
}

int Img_SaveMK86(const char *filename, u16 xms_handle, const GEOMETRY *geo, const char *label)
{
    FILE *fp;
    MK86_HEADER hdr;
    u8 *buf;
    u32 offset;
    u32 crc;
    u16 chunk;

    buf = (u8 *)malloc(IO_CHUNK);
    if (!buf) {
        return -1;
    }

    fp = fopen(filename, "wb");
    if (!fp) {
        free(buf);
        return -2;
    }

    memset(&hdr, 0, sizeof(hdr));
    memcpy(hdr.magic, "MK86", 4);
    hdr.version     = 0x0100;
    hdr.cylinders   = (u8)geo->cylinders;
    hdr.heads       = (u8)geo->heads;
    hdr.sectors     = (u8)geo->sectors;
    hdr.sector_size = 512;
    if (label) {
        strncpy(hdr.label, label, 11);
    }

    fwrite(&hdr, sizeof(hdr), 1, fp);

    crc = 0xFFFFFFFFUL;
    offset = 0UL;
    while (offset < geo->total_bytes) {
        chunk = (u16)((geo->total_bytes - offset > IO_CHUNK) ? IO_CHUNK : (geo->total_bytes - offset));
        if (XMS_CopyFromXMS((void far *)buf, xms_handle, offset, (u32)chunk) != 0) {
            fclose(fp);
            free(buf);
            return -3;
        }
        crc = UpdateCRC32(crc, buf, chunk);
        if (fwrite(buf, 1, chunk, fp) != chunk) {
            fclose(fp);
            free(buf);
            return -4;
        }
        offset += (u32)chunk;
    }

    hdr.data_crc32 = crc ^ 0xFFFFFFFFUL;
    fseek(fp, 0L, SEEK_SET);
    fwrite(&hdr, sizeof(hdr), 1, fp);

    fclose(fp);
    free(buf);
    return 0;
}

int Img_LoadMK86(const char *filename, u16 xms_handle, GEOMETRY *geo)
{
    FILE *fp;
    MK86_HEADER hdr;
    u8 *buf;
    u32 offset;
    u32 total;
    u32 crc;
    u16 chunk;

    fp = fopen(filename, "rb");
    if (!fp) {
        return -1;
    }

    if (fread(&hdr, sizeof(hdr), 1, fp) != 1 || memcmp(hdr.magic, "MK86", 4) != 0) {
        fclose(fp);
        return -2;
    }

    buf = (u8 *)malloc(IO_CHUNK);
    if (!buf) {
        fclose(fp);
        return -3;
    }

    total = (u32)hdr.cylinders * (u32)hdr.heads * (u32)hdr.sectors * (u32)hdr.sector_size;
    crc = 0xFFFFFFFFUL;
    offset = 0UL;

    while (offset < total) {
        chunk = (u16)((total - offset > IO_CHUNK) ? IO_CHUNK : (total - offset));
        if (fread(buf, 1, chunk, fp) != chunk) {
            fclose(fp);
            free(buf);
            return -4;
        }
        crc = UpdateCRC32(crc, buf, chunk);
        if (XMS_CopyToXMS(xms_handle, offset, (const void far *)buf, (u32)chunk) != 0) {
            fclose(fp);
            free(buf);
            return -5;
        }
        offset += (u32)chunk;
    }

    fclose(fp);
    free(buf);

    if ((crc ^ 0xFFFFFFFFUL) != hdr.data_crc32) {
        return -6;
    }

    geo->name        = "MK86 Image";
    geo->cylinders   = hdr.cylinders;
    geo->heads       = hdr.heads;
    geo->sectors     = hdr.sectors;
    geo->total_bytes = total;
    return 0;
}

int Img_SaveRaw(const char *filename, u16 xms_handle, const GEOMETRY *geo)
{
    FILE *fp;
    u8 *buf;
    u32 offset;
    u16 chunk;

    buf = (u8 *)malloc(IO_CHUNK);
    if (!buf) {
        return -1;
    }

    fp = fopen(filename, "wb");
    if (!fp) {
        free(buf);
        return -2;
    }

    offset = 0UL;
    while (offset < geo->total_bytes) {
        chunk = (u16)((geo->total_bytes - offset > IO_CHUNK) ? IO_CHUNK : (geo->total_bytes - offset));
        if (XMS_CopyFromXMS((void far *)buf, xms_handle, offset, (u32)chunk) != 0 ||
            fwrite(buf, 1, chunk, fp) != chunk) {
            fclose(fp);
            free(buf);
            return -3;
        }
        offset += (u32)chunk;
    }

    fclose(fp);
    free(buf);
    return 0;
}

int Img_LoadRaw(const char *filename, u16 xms_handle, GEOMETRY *geo)
{
    FILE *fp;
    const GEOMETRY *detected;
    u8 *buf;
    long fsize;
    u32 offset;
    u16 chunk;

    fp = fopen(filename, "rb");
    if (!fp) {
        return -1;
    }

    fseek(fp, 0L, SEEK_END);
    fsize = ftell(fp);
    fseek(fp, 0L, SEEK_SET);

    detected = Img_DetectBySize((u32)fsize);
    if (!detected) {
        fclose(fp);
        return -2;
    }

    buf = (u8 *)malloc(IO_CHUNK);
    if (!buf) {
        fclose(fp);
        return -3;
    }

    offset = 0UL;
    while (offset < detected->total_bytes) {
        chunk = (u16)((detected->total_bytes - offset > IO_CHUNK) ? IO_CHUNK : (detected->total_bytes - offset));
        if (fread(buf, 1, chunk, fp) != chunk ||
            XMS_CopyToXMS(xms_handle, offset, (const void far *)buf, (u32)chunk) != 0) {
            fclose(fp);
            free(buf);
            return -4;
        }
        offset += (u32)chunk;
    }

    fclose(fp);
    free(buf);
    *geo = *detected;
    return 0;
}
