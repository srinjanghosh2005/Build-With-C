#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <errno.h>
#include <stdint.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <process.h>
#define close(fd) closesocket((SOCKET)(uintptr_t)(fd))
#ifndef IP_HDRINCL
#define IP_HDRINCL 2
#endif
#ifndef SOL_IP
#define SOL_IP IPPROTO_IP
#endif
#else
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#endif

#define Timeout 2

typedef unsigned char int8;
typedef unsigned short int int16;
typedef unsigned int int32;
typedef unsigned long long int int64;

#define zero(ptr, size) memset((ptr), 0, (size))
int8 *todotted(uint32_t address);

#define show(x) _Generic((x),   \
    ip*:    showip($1 # x, (ip *)(x)),  \
    icmp*:  showicmp($1 # x, (icmp *)(x)) \
)
#define eval(x) _Generic((x),   \
    ip*:    evalip((ip *)(x)),  \
    icmp*:  evalicmp((icmp *)(x)) \
)

#define $1 (int8 *)
#define $2 (int16)
#define $4 (int32)
#define $8 (int64)
#define $c (char *)
#define $i (int)

enum e_type {
    unassigned = 0,
    echo,
    echoreply,
    L4icmp,
    L4tcp,
    L4udp
};
typedef enum e_type type;

struct s_rawicmp {
    int8 type;
    int8 code;
    int16 checksum;
    int8 data[];
};

struct s_icmp {
    type kind;
    int16 size;
    int8 *data;
};
typedef struct s_icmp icmp;

struct s_ip {
    type kind;
    int32 src;
    int32 dst;
    int16 id;
    icmp *payload;
};
typedef struct s_ip ip;

struct s_rawip {
    int8 version_ihl;
    int8 dscp_ecn;
    int16 length;
    int16 id;
    int16 flags_offset;
    int8 ttl;
    int8 protocol;
    int16 checksum;
    int32 src;
    int32 dst;
    int8 options[];
};

struct s_ping {
    int16 id;
    int16 seq;
    int8 data[];
};

int main(int,char**);
void copy(int8*,int8*,int16);
int16 checksum(int8*,int16);
int32 setup(void);

int16 endian16(int16);
int16 stringlen(int8*);

// icmp
icmp *mkicmp(type,const int8*,int16);
int8 *evalicmp(icmp*);
void showicmp(int8*,icmp*);
bool sendping(int8*,int8*,int16,int16);

// ip
ip *mkip(type,const int8*,const int8*,int16,int16*);
int8 *evalip(ip*);
void showip(int8*,ip*);
bool sendip(int32,ip*);
ip *recvip(int32);