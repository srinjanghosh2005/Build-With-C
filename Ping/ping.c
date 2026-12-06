#include "ping.h"

int16 stringlen(int8 *src) {
    int8 *p;
    int16 n;

    for (n=0, p=src; *p; n++, p++);
    return n;
}

int8 *todotted(uint32_t address) {
    static int8 result[16];
    struct in_addr addr;

    addr.s_addr = address;
    snprintf((char *)result, sizeof(result), "%s", inet_ntoa(addr));
    return result;
}

ip *recvip(int32 s) {
    int8 buf[1600];
    ip *ippkt;
    struct s_rawip *raw;
    int ret;
    int16 n;
    int8 src[16], dst[16];
    int16 id;
    type kind;
    int16 csum;
    struct s_rawicmp *ricmp;
    icmp *icmppkt;
    type icmpkind;
    struct s_ping *pingpkt;
    int16 icmpcsum;
    int16 len;
    int8 *tmp;

    if (s <= 0)
        return (ip *)0;

    zero($1 &buf, 1600);
    ret = recvfrom((SOCKET)s, (char *)buf, sizeof(buf) - 1, 0, NULL, NULL);
    if (ret < 0)
        return (ip *)0;
    else
        n = $2 ret;

    raw = (struct s_rawip *)&buf;
    id = $2 ntohs(*(uint16_t *)(buf + 4));
    
    zero($1 &src, 16);
    zero($1 &dst, 16);
    
    uint32_t src_addr = *(uint32_t *)(buf + 12);
    tmp = todotted(src_addr);
    len = stringlen(tmp);
    copy($1 &src, tmp, len);

    uint32_t dst_addr = *(uint32_t *)(buf + 16);
    tmp = todotted(dst_addr);
    len = stringlen(tmp);
    copy($1 &dst, tmp, len);

    int16 header_len = (buf[0] & 0x0f) * 4;
    if (header_len < 20 || header_len > n)
        return (ip *)0;
    csum = checksum(buf, header_len);
    if (csum) {
        fprintf(stderr, "Received packet with malformed checksum: 0x%.04hx\n",
            $i raw->checksum);
        return (ip *)0;
    }

    kind = (buf[9] == 1)
            ? L4icmp :
        unassigned;
    
    if (kind != L4icmp) {
        fprintf(stderr, "Unsupported packet type received: 0x%.04hx\n",
            $i buf[9]);
        return (ip *)0;
    }
    ippkt = mkip(kind, src, dst, id, 0);
    n -= header_len;
    if (!n) {
        ippkt->payload = (icmp *)0;
        return ippkt;
    }

    ricmp = (struct s_rawicmp *)(buf + header_len);
    if ((ricmp->type == 8) && !ricmp->code)
        icmpkind = echo;
    else if (!ricmp->type && !ricmp->code)
        icmpkind = echoreply;
    else
        icmpkind = unassigned;

    if (icmpkind == unassigned)
        return recvip(s);

    // add check for multiple of 2
    icmpcsum = checksum($1 ricmp, n);
    if (icmpcsum) {
        fprintf(stderr, "ICMP checksum failed: 0x%.04hx\n",
            $i ricmp->checksum);
        return (ip *)0;
    }

    n -= sizeof(struct s_rawicmp);
    if (!n)
        pingpkt = (struct s_ping *)0;
    else
        pingpkt = (struct s_ping *)malloc($i n);

    zero($1 pingpkt, n);
    copy($1 pingpkt, ricmp->data, n);

    icmppkt = mkicmp(icmpkind, $1 pingpkt, n);
    if (!icmppkt)
        return ippkt;
    else
        ippkt->payload = icmppkt;

    return ippkt;
}

bool sendip(int32 s, ip *pkt) {
    int8 *raw;
    int16 n;
    signed int ret;
    struct sockaddr_in sock;

    if (s <= 0 || !pkt)
        return false;

    zero($1 &sock, sizeof(sock));
    sock.sin_family = AF_INET;
    raw = eval(pkt);
    n =
    (
        sizeof(struct s_rawip)
        + sizeof(struct s_rawicmp)
        + pkt->payload->size
    );

    sock.sin_addr.s_addr = (uint32_t)pkt->dst;
    ret = sendto($i s, (const char *)raw, $i n, 0 /*MSG_DONTWAIT*/,
        (const struct sockaddr *)&sock, sizeof(sock));

    free(raw);

    if (ret < 0)
        return false;
    else
        return true;
}

int32 setup() {
    int32 s;
#ifndef _WIN32
    int32 one;
    signed int tmp;
    struct timeval tv;
#else
    signed int tmp;
#endif

#ifdef _WIN32
    WSADATA wsa;
    DWORD timeout = Timeout * 1000;
    SOCKET sock;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 0;
    tmp = (signed int)socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    sock = (SOCKET)tmp;
    if (tmp == (signed int)INVALID_SOCKET)
        s = $4 0;
    else
        s = $4 sock;

    if (s)
        setsockopt((SOCKET)s, SOL_SOCKET, SO_RCVTIMEO,
            (const char *)&timeout, sizeof(timeout));
    return s;
#else
    tv.tv_sec = Timeout;
    tv.tv_usec = 0;

    one = $4 1;
    tmp = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (tmp > 2)
        s = $4 tmp;
    else
        s = $4 0;
    
    if (s)
        setsockopt($i s, SOL_IP, IP_HDRINCL,
        (unsigned int *)&one, sizeof(int32));
    if (s)
        setsockopt($i s, SOL_SOCKET, SO_RCVTIMEO,
        &tv, sizeof(struct timeval));
    
    return s;
#endif
}

ip *mkip(type kind, const int8 *src, const int8 *dst, int16 id_, int16 *cntptr) {
    int16 id;
    int16 size;
    ip *pkt;

    if (!kind || !src || !dst)
        return (ip *)0;

    if (id_)
        id = id_;
    else
        id = *cntptr++;
    
    size = sizeof(struct s_ip);
    pkt = (ip *)malloc($i size);
    assert(pkt);
    zero($1 pkt, size);

    pkt->kind = kind;
    pkt->id = id;
    pkt->src = inet_addr($c src);
    pkt->dst = inet_addr($c dst);
    pkt->payload = (icmp *)0;

    if (!pkt->dst) {
        free(pkt);
        return (ip *)0;
    }

    return pkt;
}

void showip(int8 *ident, ip *pkt) {
    int16 n;

    if (!pkt)
        return;

    if (pkt->payload)
        n = sizeof(struct s_rawip)
            + pkt->payload->size;
    else
        n = sizeof(struct s_rawip);

    if (pkt->kind == L4icmp)
        n += sizeof(struct s_rawicmp);

    printf("(ip *)%s = {\n", $c ident);
    printf("  size:\t %d bytes total\n", $i n);
    printf("  kind:\t 0x%.02hhx\n", (char)pkt->kind);
    printf("  id:\t 0x%.02hhx\n", $i pkt->id);
    printf("  src:\t %s\n", $c todotted(pkt->src));
    printf("  dst:\t %s\n", $c todotted(pkt->dst));
    printf("}\n");

    if (pkt->payload)
        show(pkt->payload);

    return;
}

int16 endian16(int16 x) {
    int8 a, b;
    int16 y;

    b = (x & 0x00ff);
    a = ((x & 0xff00)>>8);
    y = (b << 8)
            | a;
        
    return y;
}

int16 checksum(int8 *pkt, int16 size) {
    uint32_t sum = 0;
    int16 i;

    for (i = 0; i + 1 < size; i += 2)
        sum += ((uint16_t)pkt[i] << 8) | (uint8_t)pkt[i + 1];
    if (size & 1)
        sum += (uint16_t)pkt[size - 1] << 8;

    while (sum >> 16)
        sum = (sum & 0xffff) + (sum >> 16);

    return (int16)(~sum & 0xffff);
}

int8 *evalip(ip *pkt) {
    int16 check;
    int16 total_len;
    int16 icmp_size = 0;
    int8 *ret;
    int8 *icmp;

    if (!pkt || pkt->kind != L4icmp)
        return $1 0;

    total_len = sizeof(struct s_rawip);
    if (pkt->payload) {
        icmp_size = sizeof(struct s_rawicmp) + pkt->payload->size;
        if (icmp_size & 1)
            icmp_size++;
        total_len += icmp_size;
    }

    ret = $1 malloc($i total_len);
    assert(ret);
    zero(ret, total_len);

    ret[0] = 0x45;
    ret[1] = 0;
    *(uint16_t *)(ret + 2) = htons(total_len);
    *(uint16_t *)(ret + 4) = htons(pkt->id);
    *(uint16_t *)(ret + 6) = 0;
    ret[8] = 250;
    ret[9] = 1;
    *(uint32_t *)(ret + 12) = pkt->src;
    *(uint32_t *)(ret + 16) = pkt->dst;

    check = checksum(ret, sizeof(struct s_rawip));
    *(uint16_t *)(ret + 10) = htons(check);

    if (pkt->payload) {
        icmp = evalicmp(pkt->payload);
        if (!icmp) {
            free(ret);
            return $1 0;
        }
        copy(ret + sizeof(struct s_rawip), icmp, icmp_size);
        free(icmp);
    }

    return ret;
}

int8 *evalicmp(icmp *pkt) {
    int8 *ret;
    int16 size;
    int16 check;

    if (!pkt || !pkt->data)
        return $1 0;

    size = sizeof(struct s_rawicmp) + pkt->size;
    if (size & 1)
        size++;

    ret = $1 malloc($i size);
    assert(ret);
    zero(ret, size);

    if (pkt->kind == echo)
        ret[0] = 8;
    else if (pkt->kind == echoreply)
        ret[0] = 0;
    else
        return $1 0;
    ret[1] = 0;

    copy(ret + sizeof(struct s_rawicmp), pkt->data, pkt->size);
    check = checksum(ret, size);
    *(uint16_t *)(ret + 2) = htons(check);

    return ret;
}

void copy(int8 *dst, int8* src, int16 size) {
    int16 n;
    int8 *sptr, *dptr;

    for (dptr=dst, sptr=src, n=size; n; n--)
        *dptr++ = *sptr++;
    
    return;
}

icmp *mkicmp(type kind, const int8 *data, int16 size) {
    int16 n;
    icmp *p;

    if (!data || !size)
        return (icmp *)0;
    
    n = sizeof(struct s_icmp) + size;
    p = (icmp *)malloc($i n);
    assert(p);
    zero($1 p, n);

    p->kind = kind;
    p->size = size;
    p->data = $1 data;

    return p;
}

void showicmp(int8 *ident, icmp *pkt) {
    struct s_ping *pingptr;

    if (!pkt)
        return;
    
    printf("(icmp *)%s = {\n", $c ident);
    printf("  kind:\t %s\n  size:\t %d bytes of payload\n}\npayload:\n",
        (pkt->kind == echo) ? "echo" : "echo reply",
        $i pkt->size);
    if (pkt->data)
        if ((pkt->kind == echo) || (pkt->kind == echoreply)) {
            pingptr = (struct s_ping *)pkt->data;
            printf("  id:\t %d\n  seq:\t %d\n",
                (unsigned int)endian16(pingptr->id),
                (unsigned int)endian16(pingptr->seq));
        }
    printf("\n");

    return;
}

int main2(int argc, char *argv[]) {
    int32 s;

    (void)argc;
    (void)argv;

    s = setup();
    if (s)
        printf("s=%d\n", $i s);
    else
        printf("err\n");
    close(s);

    return 0;
}

int main1(int argc, char *argv[]) {
    bool ret;
    int8 *dst;
    int8 seq;
    int16 rnd;
    int8 percent;
    int8 success;

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <destination ip>\n", *argv);
        return -1;
    }
    else
        dst = $1 argv[1];

    (void)rnd;
    srand(
#ifdef _WIN32
        _getpid()
#else
        getpid()
#endif
    );
    rnd = (rand() % 50000);

    printf("Press Ctrl-C to abort.\n"
        "Sending 5, 8-byte ICMP Echos to %s, timeout is %d seconds:\n",
            $c dst, $i Timeout);

    for (seq=1, success=0; seq<6; seq++) {
        ret = sendping($1 "0.0.0.0", dst, rnd, seq);
        if (ret) {
            printf("!");
            success++;
        }
        else
            printf(".");

        fflush(stdout);
    }

   percent = (int8)((double)((double)success / (double)--seq)*100);
   printf("\nSuccess rate is %d percent (%d/%d)\n",
        $i percent, $i success, $i seq);

   return 0;
}

bool sendping(int8 *src, int8 *dst, int16 id, int16 seq) {
    struct s_ping *str;
    int8 *raw;
    icmp *icmppkt;
    ip *ippkt;
    int16 size;
    int32 s;
    bool ret;
    ip *reply;

    size = (sizeof(struct s_ping)
        + 4);
    str = (struct s_ping *)malloc($i size);
    assert(str);
    zero($1 str, size);
    str->id = endian16(id);
    str->seq = endian16(seq);
    memcpy(str->data, "abc", 3);

    icmppkt = mkicmp(echo, $1 str, size);
    assert(icmppkt);

    ippkt = mkip(L4icmp, src, dst, 0, &id);
    assert(ippkt);
    ippkt->payload = icmppkt;

    raw = evalip(ippkt);
    if (!raw) {
        fprintf(stderr, "evalip() err\n");
        return false;
    }
    size = sizeof(struct s_rawip) + sizeof(struct s_rawicmp)
        + ippkt->payload->size;

    s = setup();
    if (!s) {
        fprintf(stderr, "setup() error\n");
        return false;
    }

    ret = sendip(s, ippkt);
    free(raw);
    free(str);

    free(icmppkt->data);
    free(icmppkt);
    free(ippkt);

    if (!ret) {
        close(s);
        return false;
    }

    reply = recvip(s);
    close(s);
    if (!reply)
        return false;
    
    if (reply->payload && reply->payload->data)
        free(reply->payload->data);
    if (reply->payload)
        free(reply->payload);
    free(reply);

    return true;
}
 
int main(int argc, char *argv[]) {
    return main1(argc, argv);
}