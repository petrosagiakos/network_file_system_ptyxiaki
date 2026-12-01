#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <assert.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <libssh2.h>
#include <libssh2_sftp.h>

#include "fs_operations.h"
#include "ssh_conn.h"

unsigned long convert_types(int flags)
{
    unsigned long sftp_flags = 0;

    // Access mode (O_RDONLY is 0, so handle it separately)
    switch (flags & O_ACCMODE) {
        case O_RDONLY:
            sftp_flags |= LIBSSH2_FXF_READ;
            break;

        case O_WRONLY:
            sftp_flags |= LIBSSH2_FXF_WRITE;
            break;

        case O_RDWR:
            sftp_flags |= LIBSSH2_FXF_READ | LIBSSH2_FXF_WRITE;
            break;
    }

    // Additional flags
    if (flags & O_APPEND)
        sftp_flags |= LIBSSH2_FXF_APPEND;

    if (flags & O_CREAT)
        sftp_flags |= LIBSSH2_FXF_CREAT;

    if (flags & O_TRUNC)
        sftp_flags |= LIBSSH2_FXF_TRUNC;

    if (flags & O_EXCL)
        sftp_flags |= LIBSSH2_FXF_EXCL;

    return sftp_flags;
}

int sp_open(const char *path, struct fuse_file_info *fi)
{   
    
    unsigned long flags = convert_types(fi->flags);
    
    LIBSSH2_SFTP_HANDLE *sftp_handle=libssh2_sftp_open(sftp_session,path,flags,0);
   if (sftp_handle == NULL) {
        return -EIO;
    }


   // fd = server_open(sock_fd,path, fi->flags);
   
   
    fi->fh = (uint64_t)sftp_handle;
    return 0;
}

int sp_read(const char *path, char *buf, size_t size, off_t offset,
        struct fuse_file_info *fi)
{
    ssize_t sz;
    uint64_t fd;
    //if (fi == NULL) {
        
      //  fd = sp_open(path, fi);
    //}
    //else {
        fd = fi->fh;
        
    //}
    if (fd == -1) {
        return -errno;
    }
    libssh2_sftp_seek((LIBSSH2_SFTP_HANDLE *)fd, (size_t)offset);
    sz = libssh2_sftp_read((LIBSSH2_SFTP_HANDLE *)fd,buf,size);
   
    

    
    if (sz == -1) {
        return -errno;
    }
    if (fi == NULL) {
        libssh2_sftp_close((LIBSSH2_SFTP_HANDLE *)fd);
    }
    return sz;
}

int sp_getattr(const char *path, struct stat *stbuf)
{
    memset(stbuf, 0, sizeof(struct stat));
    LIBSSH2_SFTP_ATTRIBUTES attrs;
     
    int st = libssh2_sftp_stat(sftp_session, path, &attrs);
     if (st < 0) {
        
        if (strcmp(path, "/") == 0) {
            stbuf->st_mode = S_IFDIR | 0755;
            stbuf->st_nlink = 2;
            stbuf->st_uid = fuse_get_context()->uid;
            stbuf->st_gid = fuse_get_context()->gid;
            return 0; 
        }
        return -ENOENT; 
    }
    if(attrs.flags & LIBSSH2_SFTP_ATTR_PERMISSIONS){
        stbuf->st_mode = attrs.permissions; //may need explicit cast
    }
    if (attrs.flags & LIBSSH2_SFTP_ATTR_ACMODTIME) {
        stbuf->st_atime = attrs.atime;
        stbuf->st_mtime = attrs.mtime;
        stbuf->st_ctime = attrs.mtime;
    }
    if (attrs.flags & LIBSSH2_SFTP_ATTR_UIDGID) {
        stbuf->st_uid = attrs.uid;
        stbuf->st_gid = attrs.gid;
    }
    if (attrs.flags & LIBSSH2_SFTP_ATTR_SIZE) {
        stbuf->st_size = attrs.filesize;
    }

     if (S_ISDIR(stbuf->st_mode)) {
        stbuf->st_nlink = 2; 
    } else {
        stbuf->st_nlink = 1;
    }
    return 0;
}

int sp_readdir(const char *path, void *buf, fuse_fill_dir_t filler,
           off_t offset, struct fuse_file_info *fi)
{
     (void) offset;
    (void) fi;
    
    

    LIBSSH2_SFTP_HANDLE *dir_handle = libssh2_sftp_opendir(sftp_session, path);
    if (!dir_handle) {
        return -ENOENT;
    }

    
    char filename[512];
    LIBSSH2_SFTP_ATTRIBUTES attrs;

    while (1) {
        
        int rc = libssh2_sftp_readdir(dir_handle, filename, sizeof(filename), &attrs);
        if (rc > 0) {
            struct stat st;
            memset(&st, 0, sizeof(st));
            
            if (attrs.flags & LIBSSH2_SFTP_ATTR_PERMISSIONS) {
                st.st_mode = attrs.permissions;
            } else {
                st.st_mode = S_IFREG;
            }


            if (filler(buf, filename, &st, 0) != 0) {
                break;
            }
        } else if (rc == 0) {
            break; 
        } else {
            libssh2_sftp_closedir(dir_handle);
            return -EIO;
        }
    }

    libssh2_sftp_closedir(dir_handle);
    return 0;
}

int sp_write(const char *path, const char *buf, size_t size, off_t offset,struct fuse_file_info *fi){
    ssize_t sz;
    uint64_t fd;
    /*if (fi == NULL) {
      
        fd = sp_open(path, fi);
    }*/
    //else {
        fd = fi->fh;
        
    //}
    if (fd == -1) {
        return -errno;
    }
    libssh2_sftp_seek((LIBSSH2_SFTP_HANDLE *)fd, (size_t)offset);
    sz = libssh2_sftp_write((LIBSSH2_SFTP_HANDLE *)fd,buf,size);
   
    

    
    if (sz == -1) {
        return -errno;
    }
    if (fi == NULL) {
        libssh2_sftp_close((LIBSSH2_SFTP_HANDLE *)fd);
    }
    return sz;
}
int sp_symlink(const char * path1, const char * path2){
     
    int r = libssh2_sftp_symlink(sftp_session,path1,path2);
    if(r<0){
        return -1;

    }
    return 0;
}
int sp_unlink(const char *path){
    
    int r = libssh2_sftp_unlink(sftp_session,path);
    if(r<0){
        return -1;

    }
    return 0;
}

int sp_create(const char *path, mode_t mode, struct fuse_file_info * fi){
    unsigned long flags = convert_types(fi->flags);
    LIBSSH2_SFTP_HANDLE *handle = libssh2_sftp_open(sftp_session, path, flags, mode);
    if (handle == NULL) {
        return -EIO;
    }

    fi->fh =  (uint64_t)handle;

   
    return 0;
}

int sp_mkdir(const char * path, mode_t mode){
    
  
    int r;
    if((r=libssh2_sftp_mkdir(sftp_session,path,mode))!=0){
  
        return r;
    }
    return 0;
}
int sp_rmdir(const char *path){
   
   if( libssh2_sftp_rmdir(sftp_session,path)!=0){
    return -1;
   }
   return 0;
}
int sp_rename(const char * old_path, const char * new_path){
   
    int r=libssh2_sftp_rename(sftp_session,old_path,new_path);
    if(r<0){
        return -1;
    }

    return 0;
}

int sp_close(const char * path, struct fuse_file_info * fi){
    int r = libssh2_sftp_close((LIBSSH2_SFTP_HANDLE *)fi->fh);
    if(r<0){
        return -1;
    }
    return 0;
}
int sp_flush(const char * path, struct fuse_file_info * fi){

	(void)path;
	LIBSSH2_SFTP_HANDLE *handle = (LIBSSH2_SFTP_HANDLE *)fi->fh;
	int r = libssh2_sftp_fsync(handle);
	if(r<0){
		return r;
	}
	return 0;

}
int sp_chown(const char * path, uid_t user, gid_t group){
	LIBSSH2_SFTP_ATTRIBUTES attrs= {0};
	attrs.flags = LIBSSH2_SFTP_ATTR_UIDGID;
	attrs.uid = user;
	attrs.gid =group;

	int r = libssh2_sftp_stat_ex(sftp_session,path,strlen(path),LIBSSH2_SFTP_SETSTAT,&attrs);
	if(r<0){
		return r;
	}
	return 0;
}
 int sp_chmod(const char * path, mode_t mode){
	LIBSSH2_SFTP_ATTRIBUTES attrs= {0};
        attrs.flags = LIBSSH2_SFTP_ATTR_PERMISSIONS;
        attrs.permissions = mode;
        

        int r = libssh2_sftp_stat_ex(sftp_session,path,strlen(path),LIBSSH2_SFTP_SETSTAT,&attrs);
        if(r<0){
                return r;
        }
        return 0;
}
int sp_trunc(const char *path, off_t size){
	LIBSSH2_SFTP_ATTRIBUTES attrs= {0};
        attrs.flags = LIBSSH2_SFTP_ATTR_SIZE;
        attrs.filesize = size;


        int r = libssh2_sftp_stat_ex(sftp_session,path,strlen(path),LIBSSH2_SFTP_SETSTAT,&attrs);
        if(r<0){
                return r;
        }
        return 0;
}
int sp_utimens(const char * path, const struct timespec tv[2]){
	LIBSSH2_SFTP_ATTRIBUTES attrs= {0};
        attrs.flags = LIBSSH2_SFTP_ATTR_ACMODTIME;
        attrs.atime = (unsigned long)tv[0].tv_sec;
	attrs.mtime = (unsigned long)tv[1].tv_sec;


        int r = libssh2_sftp_stat_ex(sftp_session,path,strlen(path),LIBSSH2_SFTP_SETSTAT,&attrs);
        if(r<0){
                return r;
        }
        return 0;
}