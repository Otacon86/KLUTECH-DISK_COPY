#pragma pack(1)

// Disk Geometry Definitions
typedef struct {
    unsigned short cylinders;
    unsigned char heads;
    unsigned char sectors_per_track;
    unsigned short sector_size;
} GEOMETRY;

// MK86 Header Structure
typedef struct {
    char magic[4];          // "MK86"
    unsigned int version;
    GEOMETRY geometry;
    unsigned int crc32;
    char label[16];         // 16-byte label
} MK86_HEADER;

// Function Prototypes
void xms_init(void);
void xms_reserve(unsigned long start, unsigned long length);
void xms_copy(unsigned long src, unsigned long dst, unsigned long length);

int diskio_read(unsigned long drive, unsigned long sector, unsigned long count, void *buffer);
int diskio_write(unsigned long drive, unsigned long sector, unsigned long count, const void *buffer);
int diskio_retry(unsigned long drive, unsigned long sector, unsigned long count, void *buffer);

int imgfmt_load(const char *filename, void **buffer);
int imgfmt_save(const char *filename, const void *buffer, unsigned long size);

void ui_init(void);
void ui_main(void);
void ui_display_status(const char *message);
void ui_error(const char *message);

#pragma pack()