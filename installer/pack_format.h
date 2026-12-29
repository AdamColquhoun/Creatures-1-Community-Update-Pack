/* Shared archive format for the Creatures 1 Community Update Pack Win95/98/NT4/2000 installer. */
#ifndef C1_PACK_FORMAT_H
#define C1_PACK_FORMAT_H

#include <stdint.h>

#define C1PACK_MAGIC      "C1UPACK1"
#define C1PACK_MAGIC_LEN  8

/* Component indices (bitmask in UI selection = 1u << comp_id) */
#define C1COMP_EXES       0u
#define C1COMP_OFFICIAL   1u
#define C1COMP_LK1        2u
#define C1COMP_OBJPACKS   3u
#define C1COMP_XMAS       4u
#define C1COMP_BREEDS     5u
#define C1COMP_COUNT      6u

/* Entry flags */
#define C1FLAG_DEFLATED        0x0001u  /* Payload is raw RFC 1951 DEFLATE; 0 = stored raw */
#define C1FLAG_BACKUP_EXE      0x0002u  /* Back up existing destination file to Backup\original_exes\ */
#define C1FLAG_BACKUP_EDEN     0x0004u  /* Back up existing Eden.sfc to Backup\Eden.sfc.bak */

#pragma pack(push, 1)
typedef struct C1PackFooter {
    char     magic[8];      /* "C1UPACK1" */
    uint32_t toc_offset;    /* File offset of TOC from start of EXE */
    uint32_t toc_size;      /* Byte size of TOC */
    uint32_t file_count;    /* Number of C1PackEntry records in TOC */
    uint32_t toc_crc32;     /* IEEE CRC32 of TOC bytes */
} C1PackFooter;

typedef struct C1PackEntry {
    uint32_t comp_id;       /* C1COMP_* */
    uint32_t flags;         /* C1FLAG_* */
    uint32_t data_offset;   /* File offset of file data from start of EXE */
    uint32_t comp_size;     /* Stored byte length in archive */
    uint32_t orig_size;     /* Uncompressed byte length */
    uint32_t orig_crc32;    /* IEEE CRC32 of uncompressed file */
    uint16_t path_len;      /* Length of ASCII relative Windows path following this struct */
} C1PackEntry;
#pragma pack(pop)

#endif /* C1_PACK_FORMAT_H */
