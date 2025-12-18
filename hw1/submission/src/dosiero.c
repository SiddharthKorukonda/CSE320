#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

#include "dosiero.h"
#include "debug.h"

#define SECTOR_SIZE         512
#define SUPERBLOCK_SECTOR   1
#define FIRST_INODE_SECTOR  2
#define INODE_SIZE          32
#define INODES_PER_SECTOR   (SECTOR_SIZE/INODE_SIZE)

#define IALLOC  0100000
#define IFMT    0060000
#define   IFDIR 0040000
#define   IFCHR 0020000
#define   IFBLK 0060000
#define ILARG   0010000
#define IREAD   0000400
#define IWRITE  0000200
#define IEXEC   0000100

static uint16_t rd16(const unsigned char *p) {
    if (!p) return 0;
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void wrerr(const char *msg) {
    if (msg) fprintf(stderr, "%s\n", msg);
}

static int scpy(char *dst, size_t dstsz, const char *src) {
    size_t ls = src ? strlen(src) : 0;
    if (dstsz == 0 || ls + 1 > dstsz) return -1;
    if (ls) memcpy(dst, src, ls);
    dst[ls] = '\0';
    return 0;
}

static int sjoin2(char *dst, size_t dstsz, const char *a, const char *b) {
    size_t la = a ? strlen(a) : 0;
    size_t lb = b ? strlen(b) : 0;
    if (dstsz == 0 || la + lb + 1 > dstsz) return -1;
    if (dst != a) {
        if (la) memcpy(dst, a, la);
    }
    if (lb) memcpy(dst + la, b, lb);
    dst[la + lb] = '\0';
    return 0;
}

static int sappendc(char *dst, size_t dstsz, char c) {
    size_t l = strlen(dst);
    if (l + 1 >= dstsz) return -1;
    dst[l] = c;
    dst[l + 1] = '\0';
    return 0;
}

static int parse_u32_decimal(const char *s, uint32_t *out) {
    if (!s || !*s || !out) return -1;
    const unsigned char *p = (const unsigned char*)s;
    uint64_t v = 0;
    while (*p) {
        if (*p < '0' || *p > '9') return -1;
        v = v * 10u + (uint64_t)(*p - '0');
        if (v > 0xFFFFFFFFu) return -1;
        p++;
    }
    *out = (uint32_t)v;
    return 0;
}

typedef struct {
    uint16_t s_isize;
    uint16_t s_fsize;
    uint16_t s_nfree;
    uint16_t s_free[100];
    uint16_t s_ninode;
    uint16_t s_inode[100];
    uint8_t  s_flock, s_ilock, s_fmod, s_ronly;
    uint16_t s_time[2];
} Super;

typedef struct {
    uint16_t i_mode;
    uint8_t  i_nlink;
    uint8_t  i_uid;
    uint8_t  i_gid;
    uint8_t  i_size0;
    uint16_t i_size1;
    uint16_t i_addr[8];
    uint16_t i_atime[2];
    uint16_t i_mtime[2];
} Inode;

typedef struct {
    FILE *fp;
    Super sb;
    uint32_t inode_start_sector;
    uint32_t data_start_sector;
    uint32_t inode_count;
} FS;

static int  read_inode(FS *fs, uint32_t inum, Inode *out);
static int  inode_is_dir(const Inode *ino);

static int sector_in_data_area(const FS *fs, uint32_t sec) {
    if (!fs) return 0;
    if (fs->sb.s_fsize == 0) return 0;
    return (sec >= fs->data_start_sector) && (sec < fs->sb.s_fsize);
}

static int read_sector(FS *fs, uint32_t sector, unsigned char *buf) {
    if (!fs || !fs->fp || !buf) return -1;
    if (sector > (uint32_t)(LONG_MAX / SECTOR_SIZE)) return -1;
    if (fs->sb.s_fsize != 0) {
        if (sector >= fs->sb.s_fsize) return -1;
    }
    long off = (long)sector * (long)SECTOR_SIZE;
    if (fseek(fs->fp, off, SEEK_SET) != 0) return -1;
    size_t n = fread(buf, 1, SECTOR_SIZE, fs->fp);
    if (n != SECTOR_SIZE) return -1;
    return 0;
}

static int fs_open(FS *fs, const char *path) {
    if (!fs || !path || !*path) {
        wrerr("Invalid disk image filename");
        return -1;
    }
    memset(fs, 0, sizeof(*fs));
    fs->fp = fopen(path, "rb");
    if (!fs->fp) {
        wrerr("Could not open disk image file");
        return -1;
    }
    unsigned char sbuf[SECTOR_SIZE];
    if (read_sector(fs, SUPERBLOCK_SECTOR, sbuf) != 0) {
        wrerr("Failed reading superblock");
        fclose(fs->fp);
        fs->fp = NULL;
        return -1;
    }
    fs->sb.s_isize = rd16(&sbuf[0]);
    fs->sb.s_fsize = rd16(&sbuf[2]);
    fs->sb.s_nfree = rd16(&sbuf[4]);
    for (int i=0;i<100;i++) fs->sb.s_free[i] = rd16(&sbuf[6 + 2*i]);
    fs->sb.s_ninode = rd16(&sbuf[206]);
    for (int i=0;i<100;i++) fs->sb.s_inode[i] = rd16(&sbuf[208 + 2*i]);
    fs->sb.s_flock = sbuf[408];
    fs->sb.s_ilock = sbuf[409];
    fs->sb.s_fmod  = sbuf[410];
    fs->sb.s_ronly = sbuf[411];
    fs->sb.s_time[0] = rd16(&sbuf[412]);
    fs->sb.s_time[1] = rd16(&sbuf[414]);
    if (fs->sb.s_isize == 0 || fs->sb.s_fsize == 0) {
        wrerr("Invalid filesystem superblock");
        fclose(fs->fp); fs->fp = NULL;
        return -1;
    }
    if ((uint32_t)FIRST_INODE_SECTOR + (uint32_t)fs->sb.s_isize >= fs->sb.s_fsize) {
        wrerr("Corrupt filesystem layout");
        fclose(fs->fp); fs->fp = NULL;
        return -1;
    }
    fs->inode_start_sector = FIRST_INODE_SECTOR;
    fs->data_start_sector  = FIRST_INODE_SECTOR + fs->sb.s_isize;
    uint32_t max_inodes = (uint32_t)fs->sb.s_isize * (uint32_t)INODES_PER_SECTOR;
    if (fs->sb.s_isize != 0 && max_inodes / fs->sb.s_isize != INODES_PER_SECTOR) {
        wrerr("Invalid inode area size");
        fclose(fs->fp); fs->fp = NULL;
        return -1;
    }
    fs->inode_count = max_inodes;
    if (fs->inode_count == 0) {
        wrerr("No inodes");
        fclose(fs->fp); fs->fp = NULL;
        return -1;
    }
    Inode root;
    if (read_inode(fs, 1, &root) != 0 || !inode_is_dir(&root)) {
        wrerr("Corrupt filesystem (bad root)");
        fclose(fs->fp); fs->fp = NULL;
        return -1;
    }
    return 0;
}

static void fs_close(FS *fs) {
    if (fs && fs->fp) fclose(fs->fp);
}

static int read_inode(FS *fs, uint32_t inum, Inode *out) {
    if (!fs || !out) return -1;
    if (inum < 1 || inum > fs->inode_count) return -1;
    uint32_t sector = fs->inode_start_sector + (uint32_t)((inum - 1) / INODES_PER_SECTOR);
    uint32_t off    = (uint32_t)((inum - 1) % INODES_PER_SECTOR) * INODE_SIZE;
    if (sector < fs->inode_start_sector || sector >= fs->data_start_sector) return -1;
    if (off + INODE_SIZE > SECTOR_SIZE) return -1;
    unsigned char buf[SECTOR_SIZE];
    if (read_sector(fs, sector, buf) != 0) return -1;
    const unsigned char *p = &buf[off];
    out->i_mode  = rd16(&p[0]);
    out->i_nlink = p[2];
    out->i_uid   = p[3];
    out->i_gid   = p[4];
    out->i_size0 = p[5];
    out->i_size1 = rd16(&p[6]);
    for (int i = 0; i < 8; i++) out->i_addr[i] = rd16(&p[8 + 2*i]);
    out->i_atime[0] = rd16(&p[24]);
    out->i_atime[1] = rd16(&p[26]);
    out->i_mtime[0] = rd16(&p[28]);
    out->i_mtime[1] = rd16(&p[30]);
    return 0;
}

static inline int inode_is_alloc(const Inode *ino) {
    return ino && ((ino->i_mode & IALLOC) != 0);
}
static inline int inode_is_dir(const Inode *ino) {
    return ino && (((ino->i_mode & IFMT) == IFDIR));
}
static inline int inode_is_reg(const Inode *ino) {
    return ino && (((ino->i_mode & IFMT) == 0));
}
static inline int inode_is_char(const Inode *ino) {
    return ino && (((ino->i_mode & IFMT) == IFCHR));
}
static inline int inode_is_blk(const Inode *ino) {
    return ino && (((ino->i_mode & IFMT) == IFBLK));
}
static inline int inode_is_large(const Inode *ino) {
    return ino && ((ino->i_mode & ILARG) != 0);
}
static inline uint32_t inode_size(const Inode *ino) {
    if (!ino) return 0;
    return ((uint32_t)ino->i_size0 << 16) | (uint32_t)ino->i_size1;
}

typedef int (*file_chunk_cb)(const unsigned char *chunk, size_t n, void *arg);

static int for_each_data_sector(FS *fs, const Inode *ino, int (*on_sector)(uint16_t secno, void *arg), void *arg) {
    if (!fs || !ino || !on_sector) return -1;
    if (!inode_is_large(ino)) {
        for (int i = 0; i < 8; i++) {
            uint16_t sec = ino->i_addr[i];
            if (sec == 0) break;
            if (!sector_in_data_area(fs, sec)) {
                int rc = on_sector(sec, arg);
                (void)rc;
                return -1;
            }
            int rc = on_sector(sec, arg);
            if (rc) return rc;
        }
        return 0;
    } else {
        unsigned char buf[SECTOR_SIZE];
        for (int i = 0; i < 8; i++) {
            uint16_t indir = ino->i_addr[i];
            if (indir == 0) break;
            if (!sector_in_data_area(fs, indir)) {
                int rc = on_sector(indir, arg);
                (void)rc;
                return -1;
            }
            if (read_sector(fs, indir, buf) != 0) return -1;
            for (int j = 0; j < SECTOR_SIZE; j += 2) {
                uint16_t sec = rd16(&buf[j]);
                if (sec == 0) break;
                if (!sector_in_data_area(fs, sec)) {
                    int rc = on_sector(sec, arg);
                    (void)rc;
                    return -1;
                }
                int rc = on_sector(sec, arg);
                if (rc) return rc;
            }
        }
        return 0;
    }
}

typedef struct {
    FS *fs;
    uint32_t remaining;
    file_chunk_cb cb;
    void *cb_arg;
} ReadCtx;

static int stream_sector(uint16_t secno, void *arg) {
    ReadCtx *rc = (ReadCtx *)arg;
    if (!rc || !rc->fs || !rc->cb) return -1;
    if (rc->remaining == 0) return 1;
    unsigned char buf[SECTOR_SIZE];
    if (read_sector(rc->fs, secno, buf) != 0) return -1;
    size_t n = rc->remaining < SECTOR_SIZE ? rc->remaining : SECTOR_SIZE;
    if (n > 0) {
        if (rc->cb(buf, n, rc->cb_arg) != 0) return -1;
        rc->remaining -= (uint32_t)n;
    }
    return (rc->remaining == 0) ? 1 : 0;
}

static int read_file_stream(FS *fs, const Inode *ino, file_chunk_cb cb, void *cb_arg) {
    if (!fs || !ino || !cb) return -1;
    ReadCtx ctx;
    ctx.fs = fs;
    ctx.remaining = inode_size(ino);
    ctx.cb = cb;
    ctx.cb_arg = cb_arg;
    int rc = for_each_data_sector(fs, ino, stream_sector, &ctx);
    if (rc < 0) return -1;
    return 0;
}

typedef struct {
    uint16_t inum;
    char name[15];
} DirEnt;

typedef struct {
    DirEnt *v;
    size_t n, cap;
} Vec;

static void vec_init(Vec *vec) { if (vec) { vec->v=NULL; vec->n=0; vec->cap=0; } }
static void vec_free(Vec *vec) { if (vec) { free(vec->v); vec->v=NULL; vec->n=vec->cap=0; } }
static int vec_push(Vec *vec, DirEnt e) {
    if (!vec) return -1;
    if (vec->n == vec->cap) {
        size_t ncap = vec->cap ? vec->cap*2 : 16;
        DirEnt *nv = (DirEnt*)realloc(vec->v, ncap * sizeof(DirEnt));
        if (!nv) return -1;
        vec->v = nv; vec->cap = ncap;
    }
    vec->v[vec->n++] = e;
    return 0;
}

typedef struct {
    FS *fs;
    uint32_t dir_inum;
    int (*on_entry)(uint32_t dir_inum, uint32_t index, uint16_t inum, const char name14[14], void *arg);
    void *arg;
    unsigned char spill[16];
    size_t spilln;
    uint32_t idx;
} DirScanCtx;

static int dirscan_cb(const unsigned char *chunk, size_t n, void *arg) {
    DirScanCtx *ctx = (DirScanCtx*)arg;
    size_t off = 0;
    if (ctx->spilln > 0) {
        size_t need = 16 - ctx->spilln;
        size_t take = (n < need) ? n : need;
        if (take) memcpy(ctx->spill + ctx->spilln, chunk, take);
        ctx->spilln += take;
        off += take;
        if (ctx->spilln == 16) {
            uint16_t inum = rd16(ctx->spill);
            char nm[14];
            memcpy(nm, ctx->spill + 2, 14);
            if (ctx->on_entry(ctx->dir_inum, ctx->idx, inum, nm, ctx->arg) != 0) return -1;
            ctx->idx++;
            ctx->spilln = 0;
        } else {
            return 0;
        }
    }
    while (off + 16 <= n) {
        const unsigned char *p = &chunk[off];
        uint16_t inum = rd16(p);
        char nm[14];
        memcpy(nm, p+2, 14);
        if (ctx->on_entry(ctx->dir_inum, ctx->idx, inum, nm, ctx->arg) != 0) return -1;
        ctx->idx++;
        off += 16;
    }
    if (off < n) {
        memcpy(ctx->spill, chunk + off, n - off);
        ctx->spilln = n - off;
    }
    return 0;
}

static int scan_directory_raw(FS *fs, uint32_t dir_inum,
                              int (*on_entry)(uint32_t,uint32_t,uint16_t,const char[14],void*),
                              void *arg) {
    Inode ino;
    if (read_inode(fs, dir_inum, &ino) != 0 || !inode_is_dir(&ino)) return -1;
    DirScanCtx ctx;
    ctx.fs = fs; ctx.dir_inum = dir_inum; ctx.on_entry = on_entry; ctx.arg = arg;
    ctx.spilln = 0; ctx.idx = 0;
    return read_file_stream(fs, &ino, dirscan_cb, &ctx);
}

typedef struct {
    Vec *vec;
    unsigned char spill[16];
    size_t spilln;
} DirCollect;

static int collect_dir_bytes_cb(const unsigned char *chunk, size_t n, void *arg) {
    DirCollect *dc = (DirCollect*)arg;
    if (!dc || !dc->vec || (!chunk && n)) return -1;
    Vec *vec = dc->vec;
    size_t off = 0;
    if (dc->spilln > 0) {
        size_t need = 16 - dc->spilln;
        size_t take = (n < need) ? n : need;
        if (take) memcpy(dc->spill + dc->spilln, chunk, take);
        dc->spilln += take;
        off += take;
        if (dc->spilln == 16) {
            uint16_t inum = rd16(dc->spill);
            if (inum != 0) {
                DirEnt e;
                e.inum = inum;
                size_t k;
                for (k = 0; k < 14 && dc->spill[2+k] != '\0'; k++) e.name[k] = (char)dc->spill[2+k];
                e.name[k] = '\0';
                if (vec_push(vec, e) != 0) return -1;
            }
            dc->spilln = 0;
        } else {
            return 0;
        }
    }
    while (off + 16 <= n) {
        const unsigned char *p = &chunk[off];
        uint16_t inum = rd16(p);
        if (inum != 0) {
            DirEnt e;
            e.inum = inum;
            size_t k;
            for (k = 0; k < 14 && p[2+k] != '\0'; k++) e.name[k] = (char)p[2+k];
            e.name[k] = '\0';
            if (vec_push(vec, e) != 0) return -1;
        }
        off += 16;
    }
    if (off < n) {
        dc->spilln = n - off;
        memcpy(dc->spill, &chunk[off], dc->spilln);
    }
    return 0;
}

static int load_directory(FS *fs, uint32_t inum, Vec *out) {
    if (!fs || !out) return -1;
    vec_init(out);
    Inode ino;
    if (read_inode(fs, inum, &ino) != 0) { vec_free(out); return -1; }
    if (!inode_is_dir(&ino)) { vec_free(out); return -1; }
    DirCollect dc;
    dc.vec = out;
    dc.spilln = 0;
    if (read_file_stream(fs, &ino, collect_dir_bytes_cb, &dc) != 0) {
        vec_free(out);
        return -1;
    }
    return 0;
}

static int find_in_dir(FS *fs, uint32_t dir_inum, const char *name, uint32_t *out_inum) {
    if (!fs || !name || !out_inum) return -1;
    Vec ents;
    if (load_directory(fs, dir_inum, &ents) != 0) return -1;
    int found = 0;
    for (size_t i = 0; i < ents.n; i++) {
        if (strcmp(ents.v[i].name, name) == 0) {
            *out_inum = ents.v[i].inum;
            found = 1;
            break;
        }
    }
    vec_free(&ents);
    return found ? 0 : 1;
}

static int resolve_absolute(FS *fs, const char *path, uint32_t *out_inum) {
    if (!fs || !path || !out_inum || path[0] != '/') return -1;
    uint32_t cur = 1;
    Inode ino;
    if (read_inode(fs, cur, &ino) != 0) return -1;
    const char *p = path;
    while (*p == '/') p++;
    char comp[256];
    while (*p) {
        size_t k = 0;
        while (*p && *p != '/') {
            if (k+1 < sizeof(comp)) comp[k++] = *p;
            p++;
        }
        comp[k] = '\0';
        while (*p == '/') p++;
        if (k == 0) break;
        if (!inode_is_dir(&ino)) return 1;
        uint32_t child = 0;
        int r = find_in_dir(fs, cur, comp, &child);
        if (r != 0) return 1;
        cur = child;
        if (read_inode(fs, cur, &ino) != 0) return -1;
    }
    *out_inum = cur;
    return 0;
}

static int write_stdout_cb(const unsigned char *chunk, size_t n, void *arg) {
    (void)arg;
    if (!chunk && n) return -1;
    if (n == 0) return 0;
    size_t w = fwrite(chunk, 1, n, stdout);
    if (w != n) return -1;
    return 0;
}

static int list_dir_recursive_internal(FS *fs, uint32_t dir_inum, const char *prefix, unsigned depth) {
    if (depth > 2048) return -1;
    Vec ents;
    if (load_directory(fs, dir_inum, &ents) != 0) return -1;
    for (size_t i = 0; i < ents.n; i++) {
        DirEnt *e = &ents.v[i];
        Inode child;
        if (read_inode(fs, e->inum, &child) != 0) { vec_free(&ents); return -1; }
        char path[1024];
        if (sjoin2(path, sizeof(path), (prefix && *prefix) ? prefix : "", e->name) != 0) {
            vec_free(&ents); return -1;
        }
        if (inode_is_dir(&child)) {
            char to_print[1024];
            if (scpy(to_print, sizeof(to_print), path) != 0) { vec_free(&ents); return -1; }
            if (sappendc(to_print, sizeof(to_print), '/') != 0) { vec_free(&ents); return -1; }
            if (sappendc(to_print, sizeof(to_print), '\n') != 0) { vec_free(&ents); return -1; }
            if (fputs(to_print, stdout) == EOF) { vec_free(&ents); return -1; }
            char subprefix[1024];
            if (scpy(subprefix, sizeof(subprefix), path) != 0) { vec_free(&ents); return -1; }
            if (sappendc(subprefix, sizeof(subprefix), '/') != 0) { vec_free(&ents); return -1; }
            if (strcmp(e->name, ".") != 0 && strcmp(e->name, "..") != 0) {
                if (list_dir_recursive_internal(fs, e->inum, subprefix, depth+1) != 0) {
                    vec_free(&ents); return -1;
                }
            }
        } else {
            if (sappendc(path, sizeof(path), '\n') != 0) { vec_free(&ents); return -1; }
            if (fputs(path, stdout) == EOF) { vec_free(&ents); return -1; }
        }
    }
    vec_free(&ents);
    return 0;
}

static int list_dir_recursive(FS *fs, uint32_t dir_inum, const char *prefix) {
    return list_dir_recursive_internal(fs, dir_inum, prefix, 0);
}

static int canonical_path_for_directory(FS *fs, uint32_t dir_inum, char *out, size_t outsz) {
    if (!fs || !out || outsz == 0) return -1;
    if (dir_inum < 1 || dir_inum > fs->inode_count) return -1;
    if (dir_inum == 1) {
        if (outsz < 2) return -1;
        out[0] = '/'; out[1] = '\0';
        return 0;
    }
    char comps[256][15];
    size_t ncomp = 0;
    uint32_t cur = dir_inum;
    for (size_t guard = 0; guard < 100000; guard++) {
        uint32_t parent = 0;
        if (find_in_dir(fs, cur, "..", &parent) != 0) return -1;
        Vec ents;
        if (load_directory(fs, parent, &ents) != 0) return -1;
        int found = 0;
        for (size_t i = 0; i < ents.n; i++) {
            if (ents.v[i].inum == cur) {
                if (strcmp(ents.v[i].name, ".") == 0 || strcmp(ents.v[i].name, "..") == 0) {
                    continue;
                }
                strncpy(comps[ncomp], ents.v[i].name, sizeof(comps[ncomp])-1);
                comps[ncomp][sizeof(comps[ncomp])-1] = '\0';
                ncomp++;
                found = 1;
                break;
            }
        }
        vec_free(&ents);
        if (!found) return -1;
        if (parent == 1) break;
        cur = parent;
        if (ncomp >= 256) return -1;
    }
    if (outsz < 2) return -1;
    out[0] = '/'; out[1] = '\0';
    for (size_t i = 0; i < ncomp; i++) {
        const char *name = comps[ncomp - 1 - i];
        if (sjoin2(out, outsz, out, name) != 0) return -1;
        if (sappendc(out, outsz, '/') != 0) return -1;
    }
    return 0;
}

static void octal_pad(char *dst, size_t width, unsigned long v) {
    char tmp[64];
    size_t k = 0;
    if (v == 0) {
        tmp[k++] = '0';
    } else {
        while (v > 0 && k < sizeof(tmp)) {
            tmp[k++] = (char)('0' + (v & 7));
            v >>= 3;
        }
    }
    if (width > 0) {
        for (size_t i = 0; i < width; i++) dst[i] = '0';
        size_t n = (k > width) ? width : k;
        for (size_t i = 0; i < n; i++) dst[width - 1 - i] = tmp[i];
    }
}

static int write_pad_even(size_t n) {
    if (n & 1) {
        if (fputc('\0', stdout) == EOF) return -1;
    }
    return 0;
}

static unsigned long ino_mtime32(const Inode *ino) {
    return ((unsigned long)ino->i_mtime[0] << 16) | (unsigned long)ino->i_mtime[1];
}

static int cpio_emit_entry(FS *fs, uint32_t inum, const char *absname) {
    Inode ino;
    if (read_inode(fs, inum, &ino) != 0) return -1;
    char hdr[76];
    memset(hdr, 0, sizeof(hdr));
    memcpy(hdr, "070707", 6);
    octal_pad(hdr+6,   6, 0UL);
    octal_pad(hdr+12,  6, (unsigned long)inum);
    unsigned long mode = (unsigned long)(ino.i_mode & 077777);
    octal_pad(hdr+18,  6, mode);
    octal_pad(hdr+24,  6, (unsigned long)ino.i_uid);
    octal_pad(hdr+30,  6, (unsigned long)ino.i_gid);
    octal_pad(hdr+36,  6, (unsigned long)ino.i_nlink);
    unsigned long rdev = 0UL;
    if (inode_is_char(&ino) || inode_is_blk(&ino)) rdev = (unsigned long)ino.i_addr[0];
    octal_pad(hdr+42,  6, rdev);
    octal_pad(hdr+48, 11, ino_mtime32(&ino));
    size_t namesize = strlen(absname) + 1;
    octal_pad(hdr+59,  6, (unsigned long)namesize);
    unsigned long fsz = 0UL;
    if (inode_is_reg(&ino)) fsz = (unsigned long)inode_size(&ino);
    octal_pad(hdr+65, 11, fsz);
    if (fwrite(hdr, 1, 76, stdout) != 76) return -1;
    if (fwrite(absname, 1, namesize, stdout) != namesize) return -1;
    if (write_pad_even(76 + namesize) != 0) return -1;
    if (fsz > 0) {
        if (read_file_stream(fs, &ino, write_stdout_cb, NULL) != 0) return -1;
        if (write_pad_even(fsz) != 0) return -1;
    }
    return 0;
}

static int cpio_emit_trailer(void) {
    const char *name = "TRAILER!!!";
    char hdr[76]; memset(hdr, 0, sizeof(hdr));
    memcpy(hdr, "070707", 6);
    octal_pad(hdr+6,   6, 0UL);
    octal_pad(hdr+12,  6, 0UL);
    octal_pad(hdr+18,  6, 0UL);
    octal_pad(hdr+24,  6, 0UL);
    octal_pad(hdr+30,  6, 0UL);
    octal_pad(hdr+36,  6, 0UL);
    octal_pad(hdr+42,  6, 0UL);
    octal_pad(hdr+48, 11, 0UL);
    octal_pad(hdr+59,  6, (unsigned long)(strlen(name)+1));
    octal_pad(hdr+65, 11, 0UL);
    if (fwrite(hdr, 1, 76, stdout) != 76) return -1;
    if (fwrite(name, 1, strlen(name)+1, stdout) != strlen(name)+1) return -1;
    if (write_pad_even(76 + (strlen(name)+1)) != 0) return -1;
    return 0;
}

static void name14_to_c(const char name14[14], char out[15]) {
    size_t k=0;
    while (k<14 && name14[k] != '\0') { out[k]=name14[k]; k++; }
    out[k]='\0';
}

typedef struct {
    FS *fs;
    uint32_t inum;
    uint32_t *sector_claimed_by;
    uint8_t  *sector_dupe_reported;
    int *errcount;
} ClaimCtx;

static void claim_sector(ClaimCtx *cc, uint16_t sec) {
    if (!sector_in_data_area(cc->fs, sec)) {
        printf("BAD-BLOCK %u %u\n", (unsigned)cc->inum, (unsigned)sec);
        (*cc->errcount)++;
        return;
    }
    if (cc->sector_claimed_by[sec] == 0) {
        cc->sector_claimed_by[sec] = cc->inum;
    } else if (cc->sector_claimed_by[sec] != cc->inum) {
        if (!cc->sector_dupe_reported[sec]) {
            printf("DUPLICATE %u\n", (unsigned)sec);
            (*cc->errcount)++;
            cc->sector_dupe_reported[sec] = 1;
        }
    }
}

static void walk_inode_sectors(FS *fs, uint32_t inum,
                               uint32_t *claimed_by,
                               uint8_t *dupe_flag,
                               int *errcount) {
    Inode ino;
    if (read_inode(fs, inum, &ino) != 0) return;
    ClaimCtx cc; cc.fs=fs; cc.inum=inum; cc.sector_claimed_by=claimed_by; cc.sector_dupe_reported=dupe_flag; cc.errcount = errcount;
    if (!inode_is_large(&ino)) {
        for (int i=0;i<8;i++) {
            uint16_t sec = ino.i_addr[i];
            if (!sec) break;
            claim_sector(&cc, sec);
        }
    } else {
        unsigned char buf[SECTOR_SIZE];
        for (int i=0;i<8;i++) {
            uint16_t indir = ino.i_addr[i];
            if (!indir) break;
            claim_sector(&cc, indir);
            if (!sector_in_data_area(fs, indir)) continue;
            if (read_sector(fs, indir, buf) != 0) continue;
            for (int j=0;j<SECTOR_SIZE;j+=2) {
                uint16_t sec = rd16(&buf[j]);
                if (!sec) break;
                claim_sector(&cc, sec);
            }
        }
    }
}

typedef struct {
    FS *fs;
    uint8_t *alloc;
    uint8_t *is_dir;
    uint32_t *link_actual;
    uint32_t *parent_count;
} DirWalkAcc;

static int on_entry_badentry_and_account(uint32_t dir_inum, uint32_t index, uint16_t inum, const char name14[14], void *arg) {
    DirWalkAcc *acc = (DirWalkAcc*)arg;
    uint32_t nin = acc->fs->inode_count;
    if (inum != 0 && (inum < 1 || inum > nin)) {
        printf("BAD-ENTRY %u %u\n", (unsigned)dir_inum, (unsigned)index);
    }
    if (inum >= 1 && inum <= nin) {
        acc->link_actual[inum]++;
        char nm[15]; name14_to_c(name14, nm);
        if (nm[0] != '\0' && strcmp(nm,".") != 0 && strcmp(nm,"..") != 0) {
            if (acc->is_dir[inum]) {
                acc->parent_count[inum]++;
            }
        }
    }
    return 0;
}

typedef struct {
    uint32_t inum;
    char path[1024];
} QItem;

static void enqueue(QItem *q, size_t *qh, size_t *qt, size_t qcap, QItem it) {
    size_t nxt = ((*qt)+1) % qcap;
    if (nxt == *qh) return;
    q[*qt] = it; *qt = nxt;
}
static int dequeue(QItem *q, size_t *qh, size_t *qt, size_t qcap, QItem *out) {
    if (*qh == *qt) return 0;
    *out = q[*qh]; *qh = ((*qh)+1)%qcap; return 1;
}

typedef struct {
    FS *fs;
    uint32_t nin;
    uint8_t *alloc;
    uint8_t *is_dir;
    uint8_t *reachable;
    int *errcount;
    QItem *q; size_t qcap; size_t *qh; size_t *qt;
    const char *dir_path;
} BFSArg;

static int on_entry_bfs(uint32_t dir_inum, uint32_t index, uint16_t inum, const char name14[14], void *arg) {
    (void)dir_inum; (void)index;
    BFSArg *ba = (BFSArg*)arg;
    char nm[15]; name14_to_c(name14, nm);
    if (nm[0] == '\0') return 0;
    char childpath[1024];
    if (strcmp(ba->dir_path,"/") == 0) {
        if (sjoin2(childpath, sizeof(childpath), "/", nm) != 0) return 0;
    } else {
        if (sjoin2(childpath, sizeof(childpath), ba->dir_path, nm) != 0) return 0;
    }
    if (inum >= 1 && inum <= ba->nin) {
        if (!ba->reachable[inum]) ba->reachable[inum] = 1;
        if (ba->alloc[inum] == 0) {
            printf("DANGLING %s\n", childpath);
            (*ba->errcount)++;
        } else if (ba->is_dir[inum] && strcmp(nm,".")!=0 && strcmp(nm,"..")!=0) {
            QItem nxt;
            nxt.inum = inum;
            if (scpy(nxt.path, sizeof(nxt.path), childpath) != 0) return 0;
            if (sappendc(nxt.path, sizeof(nxt.path), '/') != 0) return 0;
            enqueue(ba->q, ba->qh, ba->qt, ba->qcap, nxt);
        }
    }
    return 0;
}

static void build_freelist(FS *fs, uint8_t *is_free) {
    uint32_t nsec = fs->sb.s_fsize;
    memset(is_free, 0, nsec);
    uint8_t *seen = (uint8_t*)calloc(nsec, 1);
    uint32_t *stack = (uint32_t*)malloc(nsec * sizeof(uint32_t));
    size_t sp = 0;
    if (!seen || !stack) { free(seen); free(stack); return; }
    for (int i=0;i<fs->sb.s_nfree && i<100;i++) {
        uint16_t sec = fs->sb.s_free[i];
        if (sector_in_data_area(fs, sec)) {
            is_free[sec] = 1;
            if (!seen[sec]) { seen[sec]=1; stack[sp++] = sec; }
        }
    }
    unsigned char buf[SECTOR_SIZE];
    while (sp > 0) {
        uint32_t b = stack[--sp];
        if (!sector_in_data_area(fs, b)) continue;
        if (read_sector(fs, b, buf) != 0) continue;
        uint16_t n = rd16(buf);
        if (n == 0 || n > 100) continue;
        for (uint16_t k=1; k<=n; k++) {
            uint16_t sec = rd16(&buf[2*k]);
            if (!sector_in_data_area(fs, sec)) continue;
            is_free[sec] = 1;
            if (!seen[sec]) { seen[sec]=1; stack[sp++] = sec; }
        }
    }
    free(seen);
    free(stack);
}

static int run_archive(FS *fs) {
    char line[2048];
    while (fgets(line, sizeof(line), stdin) != NULL) {
        size_t L = strlen(line);
        while (L>0 && (line[L-1]=='\n' || line[L-1]=='\r')) { line[--L] = '\0'; }
        if (L == 0) continue;
        if (line[0] != '/') { wrerr("Archive expects absolute pathnames"); return EXIT_FAILURE; }
        uint32_t inum = 0;
        if (resolve_absolute(fs, line, &inum) != 0) { wrerr("Path not found"); return EXIT_FAILURE; }
        if (cpio_emit_entry(fs, inum, line) != 0) { wrerr("Archive write error"); return EXIT_FAILURE; }
    }
    if (cpio_emit_trailer() != 0) { wrerr("Archive write error"); return EXIT_FAILURE; }
    return EXIT_SUCCESS;
}

static int run_check(FS *fs) {
    uint32_t nin = fs->inode_count;
    uint32_t nsec = fs->sb.s_fsize;
    uint8_t *alloc = (uint8_t*)calloc(nin+1, 1);
    uint8_t *is_dir = (uint8_t*)calloc(nin+1, 1);
    uint32_t *link_actual = (uint32_t*)calloc(nin+1, sizeof(uint32_t));
    uint32_t *parent_count = (uint32_t*)calloc(nin+1, sizeof(uint32_t));
    uint32_t *sector_claimed_by = (uint32_t*)calloc(nsec, sizeof(uint32_t));
    uint8_t  *sector_dupe_reported = (uint8_t*)calloc(nsec, 1);
    uint8_t  *sector_referenced = (uint8_t*)calloc(nsec, 1);
    uint8_t  *sector_free = (uint8_t*)calloc(nsec, 1);
    uint8_t  *reachable = (uint8_t*)calloc(nin+1, 1);
    if (!alloc || !is_dir || !link_actual || !parent_count ||
        !sector_claimed_by || !sector_dupe_reported || !sector_referenced ||
        !sector_free || !reachable) {
        wrerr("Out of memory");
        free(alloc); free(is_dir); free(link_actual); free(parent_count);
        free(sector_claimed_by); free(sector_dupe_reported); free(sector_referenced);
        free(sector_free); free(reachable);
        return EXIT_FAILURE;
    }
    int errcount = 0;
    for (uint32_t i=1;i<=nin;i++) {
        Inode ino;
        if (read_inode(fs, i, &ino) != 0) continue;
        alloc[i] = inode_is_alloc(&ino) ? 1 : 0;
        is_dir[i] = inode_is_dir(&ino) ? 1 : 0;
    }
    for (uint32_t i=1;i<=nin;i++) {
        if (!alloc[i] || !is_dir[i]) continue;
        DirWalkAcc acc = { fs, alloc, is_dir, link_actual, parent_count };
        scan_directory_raw(fs, i, on_entry_badentry_and_account, &acc);
        int has_dot = 0, has_ddot = 0;
        Vec ents;
        if (load_directory(fs, i, &ents) == 0) {
            for (size_t k=0;k<ents.n;k++) {
                if (strcmp(ents.v[k].name, ".") == 0) has_dot = 1;
                else if (strcmp(ents.v[k].name, "..") == 0) has_ddot = 1;
            }
            vec_free(&ents);
        }
        if (!has_dot || !has_ddot) {
            printf("BAD-DOTS %u\n", (unsigned)i);
            errcount++;
        }
    }
    for (uint32_t i=1;i<=nin;i++) {
        if (!alloc[i]) continue;
        walk_inode_sectors(fs, i, sector_claimed_by, sector_dupe_reported, &errcount);
    }
    for (uint32_t s=fs->data_start_sector; s<fs->sb.s_fsize; s++) {
        if (sector_claimed_by[s] != 0) sector_referenced[s] = 1;
    }
    {
        size_t qcap = 8192;
        QItem *q = (QItem*)calloc(qcap, sizeof(QItem));
        size_t qh=0, qt=0;
        if (!q) { wrerr("Out of memory"); goto after_checks; }
        QItem root; root.inum = 1; root.path[0] = '/'; root.path[1] = '\0';
        enqueue(q, &qh, &qt, qcap, root);
        reachable[1] = 1;
        BFSArg barg;
        barg.fs = fs; barg.nin = nin; barg.alloc = alloc; barg.is_dir = is_dir;
        barg.reachable = reachable; barg.errcount = &errcount;
        barg.q = q; barg.qcap = qcap; barg.qh = &qh; barg.qt = &qt;
        QItem cur;
        while (dequeue(q, &qh, &qt, qcap, &cur)) {
            Inode ino;
            if (read_inode(fs, cur.inum, &ino) != 0) continue;
            if (!inode_is_dir(&ino)) continue;
            barg.dir_path = cur.path;
            scan_directory_raw(fs, cur.inum, on_entry_bfs, &barg);
        }
        free(q);
    }
    for (uint32_t i=1;i<=nin;i++) {
        if (!alloc[i]) continue;
        Inode ino; if (read_inode(fs, i, &ino) != 0) continue;
        if ((uint32_t)ino.i_nlink != link_actual[i]) {
            printf("BAD-LINK-COUNT %u\n", (unsigned)i);
            errcount++;
        }
    }
    for (uint32_t i=2;i<=nin;i++) {
        if (!alloc[i] || !is_dir[i]) continue;
        if (parent_count[i] > 1) {
            printf("MULTI-PARENT %u\n", (unsigned)i);
            errcount++;
        }
    }
    for (uint32_t i=1;i<=nin;i++) {
        if (!alloc[i]) continue;
        if (!reachable[i]) {
            printf("LOST-INODE %u\n", (unsigned)i);
            errcount++;
        }
    }
    build_freelist(fs, sector_free);
    for (uint32_t s=fs->data_start_sector; s<fs->sb.s_fsize; s++) {
        int refd = sector_referenced[s] ? 1 : 0;
        int fr   = sector_free[s] ? 1 : 0;
        if (!refd && !fr) {
            printf("LOST-BLOCK %u\n", (unsigned)s);
            errcount++;
        } else if (refd && fr) {
            printf("BAD-FREE-BLOCK %u\n", (unsigned)s);
            errcount++;
        }
    }
after_checks:
    free(alloc); free(is_dir); free(link_actual); free(parent_count);
    free(sector_claimed_by); free(sector_dupe_reported); free(sector_referenced);
    free(sector_free); free(reachable);
    return (errcount == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

static void print_usage(FILE *f) {
    fprintf(f,
        "Usage:\n"
        "  dosiero -h\n"
        "  dosiero -f <image> -x [-i inum | -n path]\n"
        "  dosiero -f <image> -r <abs-path>\n"
        "  dosiero -f <image> -p <inum>\n"
        "  dosiero -f <image> -l [-i inum | -n path]\n"
        "  dosiero -f <image> -a\n"
        "  dosiero -f <image> -c\n");
}

typedef enum { M_NONE, M_EXTRACT, M_RESOLVE, M_PATHNAME, M_LIST, M_ARCHIVE, M_CHECK } Mode;
typedef enum { ARG_NONE, ARG_INUM, ARG_NAME } ArgKind;

#define VA_MODE_NONE     0
#define VA_MODE_EXTRACT  1
#define VA_MODE_RESOLVE  2
#define VA_MODE_PATHNAME 3
#define VA_MODE_LIST     4
#define VA_MODE_ARCHIVE  5
#define VA_MODE_CHECK    6

#define VA_KIND_NONE     0
#define VA_KIND_INUM     1
#define VA_KIND_NAME     2

static int va_is_decimal_str(const char *s) {
    if (!s || !*s) return 0;
    const unsigned char *p = (const unsigned char*)s;
    while (*p) {
        if (*p < '0' || *p > '9') return 0;
        p++;
    }
    return 1;
}
static int va_is_abs_path(const char *s) { return (s && s[0] == '/'); }

static int validargs(int argc, char **argv,
                     const char **out_img,
                     int *out_mode,
                     int *out_kind,
                     const char **out_operand)
{
    const char *img = NULL;
    int mode  = VA_MODE_NONE;
    int kind  = VA_KIND_NONE;
    const char *operand = NULL;
    int saw_f = 0;
    if (argc >= 2 && argv[1] && argv[1][0] == '-' && argv[1][1] == 'h' && argv[1][2] == '\0') {
        if (out_img)     *out_img     = NULL;
        if (out_mode)    *out_mode    = VA_MODE_NONE;
        if (out_kind)    *out_kind    = VA_KIND_NONE;
        if (out_operand) *out_operand = NULL;
        return 0;
    }
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (a && a[0] == '-' && a[1] && a[2] == '\0') {
            switch (a[1]) {
                case 'f':
                    if (saw_f || i+1 >= argc) return -1;
                    img = argv[++i];
                    saw_f = 1;
                    break;
                case 'x': case 'r': case 'p': case 'l': case 'a': case 'c':
                    if (mode != VA_MODE_NONE) return -1;
                    switch (a[1]) {
                        case 'x': mode = VA_MODE_EXTRACT;  break;
                        case 'r': mode = VA_MODE_RESOLVE;  break;
                        case 'p': mode = VA_MODE_PATHNAME; break;
                        case 'l': mode = VA_MODE_LIST;     break;
                        case 'a': mode = VA_MODE_ARCHIVE;  break;
                        case 'c': mode = VA_MODE_CHECK;    break;
                    }
                    break;
                case 'i':
                    if (kind != VA_KIND_NONE) return -1;
                    kind = VA_KIND_INUM;
                    break;
                case 'n':
                    if (kind != VA_KIND_NONE) return -1;
                    kind = VA_KIND_NAME;
                    break;
                default:
                    return -1;
            }
        } else {
            if (operand) return -1;
            operand = a;
        }
    }
    if (!img) return -1;
    if (mode == VA_MODE_NONE) return -1;
    if (mode == VA_MODE_EXTRACT || mode == VA_MODE_LIST) {
        if (kind == VA_KIND_NONE || !operand) return -1;
        if (kind == VA_KIND_INUM) {
            if (!va_is_decimal_str(operand)) return -1;
            if (operand[0] == '0' && operand[1] == '\0') return -1;
        } else {
            if (!va_is_abs_path(operand)) return -1;
        }
    } else if (mode == VA_MODE_RESOLVE) {
        if (kind != VA_KIND_NONE) return -1;
        if (!operand || !va_is_abs_path(operand)) return -1;
    } else if (mode == VA_MODE_PATHNAME) {
        if (kind != VA_KIND_NONE) return -1;
        if (!operand || !va_is_decimal_str(operand)) return -1;
        if (operand[0] == '0' && operand[1] == '\0') return -1;
    } else if (mode == VA_MODE_ARCHIVE || mode == VA_MODE_CHECK) {
        if (kind != VA_KIND_NONE) return -1;
        if (operand) return -1;
    }
    if (out_img)     *out_img     = img;
    if (out_mode)    *out_mode    = mode;
    if (out_kind)    *out_kind    = kind;
    if (out_operand) *out_operand = operand;
    return 0;
}

int dosiero_main(int argc, char **argv) {
    const char *img = NULL;
    int vmode = VA_MODE_NONE;
    int vkind = VA_KIND_NONE;
    const char *operand = NULL;
    if (validargs(argc, argv, &img, &vmode, &vkind, &operand) != 0) {
        print_usage(stderr);
        return EXIT_FAILURE;
    }
    if (vmode == VA_MODE_NONE && img == NULL) {
        print_usage(stderr);
        return EXIT_SUCCESS;
    }
    Mode mode = M_NONE;
    ArgKind kind = ARG_NONE;
    switch (vmode) {
        case VA_MODE_EXTRACT:  mode = M_EXTRACT;  break;
        case VA_MODE_RESOLVE:  mode = M_RESOLVE;  break;
        case VA_MODE_PATHNAME: mode = M_PATHNAME; break;
        case VA_MODE_LIST:     mode = M_LIST;     break;
        case VA_MODE_ARCHIVE:  mode = M_ARCHIVE;  break;
        case VA_MODE_CHECK:    mode = M_CHECK;    break;
        default:               mode = M_NONE;     break;
    }
    switch (vkind) {
        case VA_KIND_INUM: kind = ARG_INUM; break;
        case VA_KIND_NAME: kind = ARG_NAME; break;
        default:           kind = ARG_NONE; break;
    }
    FS fs;
    if (fs_open(&fs, img) != 0) {
        return EXIT_FAILURE;
    }
    int ret = EXIT_FAILURE;
    if (mode == M_RESOLVE) {
        uint32_t inum = 0;
        int r = resolve_absolute(&fs, operand, &inum);
        if (r != 0) {
            wrerr("Path not found");
            goto out;
        }
        fprintf(stdout, "%u\n", (unsigned)inum);
        ret = EXIT_SUCCESS;
    } else if (mode == M_PATHNAME) {
        uint32_t x = 0;
        if (parse_u32_decimal(operand, &x) != 0) { print_usage(stderr); goto out; }
        if (x < 1 || x > fs.inode_count) { wrerr("Invalid i-number"); goto out; }
        Inode ino;
        if (read_inode(&fs, (uint32_t)x, &ino) != 0) { wrerr("Cannot read inode"); goto out; }
        if (!inode_is_dir(&ino)) { wrerr("Not a directory"); goto out; }
        char path[1024];
        if (canonical_path_for_directory(&fs, (uint32_t)x, path, sizeof(path)) != 0) {
            wrerr("Cannot compute canonical path");
            goto out;
        }
        fprintf(stdout, "%s\n", path);
        ret = EXIT_SUCCESS;
    } else if (mode == M_EXTRACT) {
        uint32_t inum = 0;
        if (kind == ARG_INUM) {
            uint32_t x = 0;
            if (parse_u32_decimal(operand, &x) != 0) { print_usage(stderr); goto out; }
            if (x < 1 || x > fs.inode_count) { wrerr("Invalid i-number"); goto out; }
            inum = x;
        } else {
            if (resolve_absolute(&fs, operand, &inum) != 0) {
                wrerr("Path not found");
                goto out;
            }
        }
        Inode ino;
        if (read_inode(&fs, inum, &ino) != 0) { wrerr("Cannot read inode"); goto out; }
        if (!inode_is_reg(&ino)) { wrerr("Not a regular file"); goto out; }
        if (read_file_stream(&fs, &ino, write_stdout_cb, NULL) != 0) {
            wrerr("I/O error");
            goto out;
        }
        ret = EXIT_SUCCESS;
    } else if (mode == M_LIST) {
        uint32_t inum = 0;
        if (kind == ARG_INUM) {
            uint32_t x = 0;
            if (parse_u32_decimal(operand, &x) != 0) { print_usage(stderr); goto out; }
            if (x < 1 || x > fs.inode_count) { wrerr("Invalid i-number"); goto out; }
            inum = x;
        } else {
            if (resolve_absolute(&fs, operand, &inum) != 0) {
                wrerr("Path not found");
                goto out;
            }
        }
        Inode ino;
        if (read_inode(&fs, inum, &ino) != 0) { wrerr("Cannot read inode"); goto out; }
        if (!inode_is_dir(&ino)) { wrerr("Not a directory"); goto out; }
        if (list_dir_recursive(&fs, inum, "") != 0) { wrerr("I/O error"); goto out; }
        ret = EXIT_SUCCESS;
    } else if (mode == M_ARCHIVE) {
        ret = run_archive(&fs);
    } else if (mode == M_CHECK) {
        ret = run_check(&fs);
    } else {
        print_usage(stderr);
        ret = EXIT_FAILURE;
    }
out:
    fs_close(&fs);
    return ret;
}
