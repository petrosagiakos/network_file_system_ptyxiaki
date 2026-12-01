#ifndef FS_OPERATIONS_H
#define FS_OPERATIONS_H

#define FUSE_USE_VERSION 26
#include <fuse.h>

unsigned long convert_types(int flags);

int sp_open(const char *path, struct fuse_file_info *fi);

 int sp_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi);

 int sp_getattr(const char *path, struct stat *stbuf);

int sp_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi);

int sp_write(const char *path, const char *buf, size_t size, off_t offset,struct fuse_file_info *fi);
 int sp_symlink(const char * path1, const char * path2);
 int sp_unlink(const char *path);
 int sp_create(const char *path, mode_t mode, struct fuse_file_info * fi);

 int sp_mkdir(const char * path, mode_t mode);
 int sp_rmdir(const char *path);
int sp_rename(const char * old_path, const char * new_path);

int sp_close(const char * path, struct fuse_file_info * fi);
int sp_flush(const char * path, struct fuse_file_info * fi);

int sp_chown(const char * path, uid_t user, gid_t group);
int sp_chmod(const char * path, mode_t mode);
int sp_trunc(const char *path, off_t size);
int sp_utimens(const char * path, const struct timespec tv[2]);

#endif