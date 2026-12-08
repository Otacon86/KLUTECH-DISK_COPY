# File Format Definitions
#ifndef FILEFORMAT_H
#define FILEFORMAT_H

#include <dos.h>

// Supported image formats
typedef enum {
    FORMAT_MK86 = 0,
    FORMAT_IMG = 1,
    FORMAT_IMA = 2
} FILE_FORMAT;

// File header structure
typedef struct {
    unsigned char magic[4]; // File identifier
    unsigned int size;      // Total file size
    FILE_FORMAT type;       // File format
} FILE_HEADER;

#endif // FILEFORMAT_H