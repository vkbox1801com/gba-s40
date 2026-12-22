#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#ifndef PRId64
#define PRId64 "lld"
#define PRIu64 "llu"
#define PRIx64 "llx"
#define PRIX64 "llX"
#define PRIi64 "lli"
#define PRId32 "d"
#define PRIu32 "u"
#define PRIx32 "x"
#define PRIdPTR "d"
#define PRIuPTR "u"
#define PRIxPTR "x"
#define PRId16 "d"
#define PRIu16 "u"
#define PRId8 "d"
#define PRIu8 "u"
#endif
#include "streams/file_stream.h"
struct RFILE { FILE* f; char path[256]; };
void filestream_vfs_init(const struct retro_vfs_interface_info* v) { (void)v; }
const char* filestream_get_path(RFILE* s) { return s ? s->path : NULL; }
RFILE* filestream_open(const char* path, unsigned mode, unsigned hints) {
 (void)hints; if (!path || !*path) return NULL;
 const char* m = "rb";
 if ((mode & RETRO_VFS_FILE_ACCESS_READ_WRITE) == RETRO_VFS_FILE_ACCESS_READ_WRITE)
  m = (mode & RETRO_VFS_FILE_ACCESS_UPDATE_EXISTING) ? "r+b" : "w+b";
 else if (mode & RETRO_VFS_FILE_ACCESS_WRITE) m = "wb";
 FILE* f = fopen(path, m); if (!f) return NULL;
 RFILE* r = (RFILE*)malloc(sizeof(RFILE)); if (!r) { fclose(f); return NULL; }
 r->f = f; strncpy(r->path, path, 255); r->path[255] = 0; return r;
}
int filestream_close(RFILE* s) { if (!s) return -1; int rc = fclose(s->f); free(s); return rc; }
int64_t filestream_read(RFILE* s, void* d, int64_t n) { return (!s || n <= 0) ? 0 : (int64_t)fread(d, 1, (size_t)n, s->f); }
int64_t filestream_write(RFILE* s, const void* d, int64_t n) { return (!s || n <= 0) ? 0 : (int64_t)fwrite(d, 1, (size_t)n, s->f); }
int64_t filestream_seek(RFILE* s, int64_t off, int w) {
 if (!s) return -1;
 int o = (w == RETRO_VFS_SEEK_POSITION_CURRENT) ? SEEK_CUR : (w == RETRO_VFS_SEEK_POSITION_END ? SEEK_END : SEEK_SET);
 return fseek(s->f, (long)off, o) == 0 ? (int64_t)ftell(s->f) : -1;
}
int64_t filestream_tell(RFILE* s) { return s ? (int64_t)ftell(s->f) : -1; }
int64_t filestream_get_size(RFILE* s) {
 if (!s) return -1; long cur = ftell(s->f);
 if (fseek(s->f, 0, SEEK_END) != 0) return -1;
 long sz = ftell(s->f); fseek(s->f, cur, SEEK_SET); return (int64_t)sz;
}
int filestream_eof(RFILE* s) { return s ? feof(s->f) : 1; }
int filestream_error(RFILE* s) { return s ? ferror(s->f) : 1; }
int filestream_flush(RFILE* s) { return s ? fflush(s->f) : -1; }
int64_t filestream_truncate(RFILE* s, int64_t l) { (void)s; (void)l; return 0; }
int filestream_getc(RFILE* s) { return s ? fgetc(s->f) : -1; }
int filestream_putc(RFILE* s, int c) { return s ? fputc(c, s->f) : -1; }
char* filestream_gets(RFILE* s, char* b, size_t n) { return s ? fgets(b, (int)n, s->f) : NULL; }
bool filestream_exists(const char* p) { if (!p) return 0; FILE* f = fopen(p, "rb"); if (!f) return 0; fclose(f); return 1; }
int filestream_delete(const char* p) { return p ? remove(p) : -1; }
int filestream_rename(const char* a, const char* c) { return (a && c) ? rename(a, c) : -1; }
int64_t filestream_read_file(const char* p, void** buf, int64_t* len) {
 RFILE* s = filestream_open(p, RETRO_VFS_FILE_ACCESS_READ, 0); if (!s) return 0;
 int64_t sz = filestream_get_size(s); if (sz < 0) { filestream_close(s); return 0; }
 void* m = malloc((size_t)(sz ? sz : 1)); if (!m) { filestream_close(s); return 0; }
 int64_t rd = filestream_read(s, m, sz); filestream_close(s);
 if (rd != sz) { free(m); return 0; } *buf = m; if (len) *len = sz; return 1;
}
bool filestream_write_file(const char* p, const void* d, int64_t sz) {
 RFILE* s = filestream_open(p, RETRO_VFS_FILE_ACCESS_WRITE, 0); if (!s) return false;
 int64_t wr = filestream_write(s, d, sz); filestream_close(s); return wr == sz;
}
int path_is_valid(const char* p) { return filestream_exists(p); }
bool path_mkdir(const char* p) { (void)p; return true; }
