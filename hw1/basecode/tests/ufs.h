#ifndef UFS_H_
#define UFS_H_

#include <stdint.h>

// Unix V5/V6 On-disk file system format.

// Disk layout:
// [ boot block | super block inode blocks | data blocks]
//
struct superblock
{
        uint16_t  s_isize;
        uint16_t  s_fsize;
        uint16_t  s_nfree;
        uint16_t  s_free[100];
        uint16_t  s_ninode;
        uint16_t  s_inode[100];
        uint8_t   s_flock;
        uint8_t   s_ilock;
        uint8_t   s_fmod;
        uint8_t   s_ronly;
        uint16_t  s_time[2];
        // Padding to achieve size of 512 bytes
        uint8_t  s_padding[96];
};

#define UFS_NADDR 8  // Number of sector numbers in inode.

// On-disk inode structure
struct inode {
        uint16_t  i_mode;
        uint8_t   i_nlink;
        uint8_t   i_uid;
        uint8_t   i_gid;
        uint8_t   i_size0;
        uint16_t  i_size1;
        uint16_t  i_addr[UFS_NADDR];
        // Padding to achieve size of 32 bytes
        // For v6, this is i_atime/i_mtime
        uint8_t   i_padding[8];
};

/* modes */
#define IALLOC  0100000
#define IFMT    060000
#define         IFDIR   040000
#define         IFCHR   020000
#define         IFBLK   060000
#define ILARG   010000
#define ISUID   04000
#define ISGID   02000
#define ISVTX   01000
#define IREAD   0400
#define IWRITE  0200
#define IEXEC   0100

// Inodes per block.
#define UFS_IPB           (BSIZE / sizeof(struct ufs_inode))

// Structure of a directory entry
struct dirent {
    uint16_t inum;
    char name[14];
};

#define ROOTINO 1                      // root i-number
#define BSIZE 512                      // filesystem block size
#define ISIZE (sizeof(struct inode))   // size of an inode
#define IPB (BSIZE/ISIZE)              // inodes per block

#define DIRENTSIZE (sizeof(struct dirent))
#define DIRENTPB (BSIZE/DIRENTSIZE)

#endif // UFS_H_