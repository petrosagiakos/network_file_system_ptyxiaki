#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <libssh2.h>
#include <libssh2_sftp.h>
#include <sys/socket.h>
#include <netdb.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "ssh_conn.h"


LIBSSH2_SESSION *ssh_session=NULL;
LIBSSH2_SFTP *sftp_session=NULL;

int connect_to_server(char *host,char *port){


    int sock_fd; //file descriptor
    struct addrinfo hints, *res; //res will hold the actual connection parameters
    int status;



    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET; //IPv4
    hints.ai_socktype = SOCK_STREAM; //TCP

    /*The getaddrinfo() function bellow parses an ip address as char*, a port as char* 
    and a dummy struct addrinfo specifing the protocol and ip version 
    to a struct addrinfo alltogether */

    status = getaddrinfo(host, port, &hints, &res); 

    if (status != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return -1;
    }

    // creating the network socket
    sock_fd = socket(res->ai_family,
                     res->ai_socktype,
                     res->ai_protocol);

    if (sock_fd == -1) {
        perror("socket");
        freeaddrinfo(res);
        return -1;
    }

    //actual connection to server
    if (connect(sock_fd, res->ai_addr, res->ai_addrlen) < 0 ) {

        perror("connect");
        close(sock_fd);
        freeaddrinfo(res);
        return -1;
    }
    return sock_fd;
}
void trim_new_line(char *str){
    int i=0;
    char c=str[0];
    while(c!='\n'){
        printf("%c | %i\n",c,i);
        i++;
        c=str[i];
    }
    str[i]='\0';
    return ; 
}
int ssh_auth(LIBSSH2_SFTP **sftp,LIBSSH2_SESSION **ssh,char *host, char * port){
     char username[MAX_USER_LENGTH];
    char password[MAX_PASS_LENGTH];
    
    printf("user:");
    fgets(username,MAX_USER_LENGTH,stdin);
    trim_new_line(username);
    printf("password: ");
    fgets(password,MAX_PASS_LENGTH,stdin);
    
    trim_new_line(password);
    printf("username: %s password: %s\n",username,password);
    
    LIBSSH2_SESSION *session;
    
    session=libssh2_session_init(); //initialize ssh session
    
    if(session==NULL){
        return -2;
    }
  
    
    int sock = connect_to_server(host,port);

    if(libssh2_session_handshake(session,sock)!=0){
        return -3;
    }
    int e;
    if((e=libssh2_userauth_password(session,username,password))!=0){
        printf("auth failed %d\n",e);
        return -4;
    }

    LIBSSH2_SFTP  *sftp_session;
    sftp_session=libssh2_sftp_init(session);

    *ssh=session;
    *sftp=sftp_session;
    /*int r;
    if((r=libssh2_sftp_mkdir(sftp_session,"upload/babis",LIBSSH2_SFTP_S_IRWXU |
                            LIBSSH2_SFTP_S_IRGRP |
                            LIBSSH2_SFTP_S_IXGRP |
                            LIBSSH2_SFTP_S_IROTH |
                            LIBSSH2_SFTP_S_IXOTH))!=0){
        printf("mkdir failed %i\n",r);
        return r;
    }
    */
    return 0;
}
int ssh_sftp_terminate_session(LIBSSH2_SESSION *session, LIBSSH2_SFTP *sftp_session){
    if(libssh2_sftp_shutdown(sftp_session)!=0){
        return -6;
    }
    libssh2_free(session,NULL);
    libssh2_exit();

    return 0;
}