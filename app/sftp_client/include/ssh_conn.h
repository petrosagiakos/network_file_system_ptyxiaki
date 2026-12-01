#ifndef SSH_CONN_H
#define SSH_CONN_H

#include <libssh2.h>
#include <libssh2_sftp.h>

#define MAX_USER_LENGTH 30
#define MAX_PASS_LENGTH 60 





extern LIBSSH2_SESSION *ssh_session;
extern LIBSSH2_SFTP *sftp_session;


int connect_to_server(char *host,char *port);
void trim_new_line(char *str);
int ssh_auth(LIBSSH2_SFTP **sftp,LIBSSH2_SESSION **ssh,char *host, char * port);
int ssh_sftp_terminate_session(LIBSSH2_SESSION *session, LIBSSH2_SFTP *sftp_session);

#endif