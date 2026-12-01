#define FUSE_USE_VERSION 26 

// gcc -Wall fuse_sftp.c -o sftpfs `pkg-config fuse libssh2 --cflags --libs`
// sudo docker run --ulimit nofile=65536:65536 -p 2223:22 -d atmoz/sftp foo:pass:::upload 

#include <fuse.h>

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

#include <dirent.h>


#include <libssh2.h>
#include <libssh2_sftp.h>
#include <sys/socket.h>
#include <netdb.h>


#include "fs_operations.h"
#include "ssh_conn.h"









static struct fuse_operations spfs_operations = {
    .open = sp_open, //done
    .read = sp_read, //done
    .getattr = sp_getattr, //done
    .readdir = sp_readdir, //todo
    .write = sp_write, //done
    //.lseek = sp_lseek,
    .unlink = sp_unlink,
    .rename = sp_rename,
    .symlink = sp_symlink,
    .create = sp_create,
    .mkdir = sp_mkdir,
    .link = NULL,
    .rmdir = sp_rmdir,
    .release = sp_close,
    .flush = sp_flush,
    .chown = sp_chown,
    .chmod = sp_chmod,
    .truncate = sp_trunc,
    .utimens = sp_utimens
};

int main(int argc, char *argv[])
{
    if (argc != 4) {
        fprintf(stderr,
                "Usage: %s <mountpoint> <server_ip> <server_port>\n",
                argv[0]);

        return EXIT_FAILURE;
    }
  
    
    
    int s1=ssh_auth(&sftp_session,&ssh_session,argv[2],argv[3]);



  
    
    char *fuse_argv[4];

    fuse_argv[0] = argv[0];
    fuse_argv[1] = "-d";
    fuse_argv[2] = "-s";
    fuse_argv[3] = argv[1];

    int fuse_argc = 4;

    int result =
        fuse_main(fuse_argc,
                  fuse_argv,
                  &spfs_operations,
                  NULL);
    ssh_sftp_terminate_session(ssh_session,sftp_session);
 

    return result;
    
}
