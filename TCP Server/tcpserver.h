#ifndef TCPSERVER_H
#define TCPSERVER_H

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>
#include <errno.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef SOCKET socket_t;
#define close_socket closesocket
#define socket_sleep(seconds) Sleep((seconds) * 1000)
#else
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
typedef int socket_t;
#define close_socket close
#define socket_sleep(seconds) sleep(seconds)
#endif

typedef unsigned char int8;
typedef unsigned short int int16;
typedef unsigned int int32;
typedef unsigned long long int int64;

#define public  __attribute__((visibility("default")))
#define private __attribute__((visibility("hidden"))) static
#define init    __attribute__((constructor))

#define $c (char *)
#define $i (int)
#define $1 (int8 *)
#define $2 (int16)
#define $4 (int32)
#define $8 (int64)

#define reterr(message) do { \
    server *_srv; \
    int16 _sz, _len; \
    const char *_msg = (message); \
\
    _len = (int16)strlen(_msg); \
    _sz = (int16)(sizeof(struct s_server) + _len + 1); \
    _srv = (server *)malloc((int)_sz); \
    assert(_srv); \
    memset((char *)_srv, 0, (int)_sz); \
    _srv->ok = &okfunction; \
    _srv->err = &errfunction; \
    _srv->status = Errstatus; \
    memcpy(_srv->errmsg, _msg, (int)_len); \
    globalsrv = _srv; \
\
    return _srv; \
} while(false)

enum {
    Errstatus,
    Okstatus
};

typedef struct s_connection connection;
typedef void (*callback)(connection *);

struct s_connection {
    socket_t fd;
    int8 host[16];
    int16 port;
    int (*recv)(char*,int);
    int (*send)(char*,int);
};

struct s_server {
    socket_t fd;
    int8 status:1;
    int16 port;
    bool (*ok)(void);
    char *(*err)(void);
    int (*listen)(void);
    callback cb;
    int8 errmsg[];
};
typedef struct s_server server;

extern server *globalsrv;
extern connection *globalconn;

int main(void);
private void handler_(connection*);
private init void start(void);
public server *tcpserver(int16,callback);
private bool okfunction(void);
private char *errfunction(void);
private int listenfunction(void);
private int recvfunction(char*,int);
private int sendfunction(char*,int);

#endif