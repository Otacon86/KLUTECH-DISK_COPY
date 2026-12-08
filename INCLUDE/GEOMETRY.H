# Disk Geometry Definitions
#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <dos.h>

// Disk geometry structure
typedef struct {
    unsigned int cylinders;
    unsigned int heads;
    unsigned int sectors;
    unsigned int bytes_per_sector;
} DISK_GEOMETRY;

// Sector size in bytes
#define SECTOR_SIZE 512

#endif // GEOMETRY_H