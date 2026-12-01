CC = gcc
CFLAGS = -Wall -Wextra -Iinclude 
CLIBS = `pkg-config fuse libssh2 --cflags --libs`
SRC = src/fuse_sftp.c src/fs_operations.c src/ssh_conn.c
OUT = bin/sftpfs

all:
	mkdir -p bin
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(CLIBS)

clean:
	rm -f $(OUT)