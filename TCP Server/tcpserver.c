#include <tcpserver.h>

public server *globalsrv;
public connection *globalconn;

#define handler()   &handler_
private void handler_(connection *conn) {
    char buf[128];

    memset(buf, 0, 128);
    conn->send("Welcome to Server\n", 18);
    conn->recv(buf, 127);
    printf("Received: '%s'\n", buf);

    return;
}

private init void start() {
    globalsrv = (server *)0;
    globalconn = (connection *)0;

    return;
}

public server *tcpserver(int16 port, callback cb) {
    signed int ret;
    socket_t s;
    socket_t socket_result;
    struct sockaddr_in sock;
    server *srv;
    int16 size;

#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        reterr("Failed to initialize Winsock");
#endif

    if (globalsrv)
        reterr("tcp server already initialized");

    socket_result = socket(AF_INET, SOCK_STREAM, 0);
#ifdef _WIN32
    if (socket_result == INVALID_SOCKET)
#else
    if (socket_result < 0)
#endif
        reterr("Failed to initialize socket");
    else
        s = socket_result;
    
    sock.sin_family = AF_INET;
    sock.sin_port = htons($i port);
    sock.sin_addr.s_addr = INADDR_ANY;

    ret = bind(s, (struct sockaddr *)&sock, sizeof(struct sockaddr));
    if (ret) {
        close_socket(s);
        reterr("Unable to bind to port");
    }

    ret = listen(s, 10);
    if (ret) {
        close_socket(s);
        reterr("Unable to listen to port");
    }
    
    size = sizeof(struct s_server);
    srv = (server *)malloc($i size);
    assert(srv);
    memset($c srv, 0, $i size);

    srv->fd = s;
    srv->port = port;
    srv->status = Okstatus;
    srv->ok = &okfunction;
    srv->err = &errfunction;
    srv->listen = &listenfunction;
    srv->cb = cb;
    globalsrv = srv;

    return srv;
}

private bool okfunction() {
    if (!globalsrv)
        return false;
    
    return (globalsrv->status == Okstatus) ?
            true :
        false;
}

private char *errfunction() {
    if (!globalsrv)
        return "tcp server not initialized";
    else if (globalsrv->status != Errstatus)
        return "no error";
    else
        return $c globalsrv->errmsg;
}

private int listenfunction() {
    socket_t s;
    socket_t accept_result;
    struct sockaddr_in sock;
#ifdef _WIN32
    int len;
    int *lenptr;
#else
    socklen_t len;
    socklen_t *lenptr;
#endif
    int16 size;
    connection *conn;

    if (!globalsrv)
        return -1;
    else if (globalsrv->status == Errstatus)
        return -1;
    
    size = sizeof(struct s_connection);
    len = sizeof(struct sockaddr_in);
    lenptr = &len;

    while (true) {
        accept_result = accept(globalsrv->fd, (struct sockaddr *)&sock, lenptr);
#ifdef _WIN32
        if (accept_result == INVALID_SOCKET) {
            socket_sleep(2);
            continue;
        }
        s = accept_result;
#else
        if (accept_result < 0) {
            socket_sleep(2);
            continue;
        }
        else
            s = accept_result;
#endif

        conn = (connection *)malloc($i size);
        if (!conn) {
            close_socket(s);
            socket_sleep(2);
            continue;
        }
        memset($c conn, 0, $i size);
        conn->fd = s;
        strncpy($c conn->host, inet_ntoa(sock.sin_addr), 15);
        conn->host[15] = '\0';
        conn->port = $2 ntohs(sock.sin_port);
        conn->send = &sendfunction;
        conn->recv = &recvfunction;
#ifdef _WIN32
        globalconn = conn;
        globalsrv->cb(conn);
        close_socket(s);
        free(conn);
        globalconn = (connection *)0;
#else
        if (fork()) {
            close_socket(s);
            if (conn)
                free(conn);
            continue;
        }

        globalconn = conn;
        globalsrv->cb(conn);
        close_socket(s);
        exit(0);
#endif
    }
    return 0;
}

private int recvfunction(char *c, int sz) {
    if (!globalconn || !c || !sz)
        return -1;
    else
#ifdef _WIN32
        return recv(globalconn->fd, c, sz, 0);
#else
        return read($i globalconn->fd, c, sz);
#endif
}

private int sendfunction(char *c, int sz) {
    if (!globalconn || !c || !sz)
        return -1;
    else
#ifdef _WIN32
        return send(globalconn->fd, c, sz, 0);
#else
        return write($i globalconn->fd, c, sz);
#endif
}

int main() {
    server *serv;

    serv = tcpserver(8585, handler());
    if (serv && !serv->ok()) {
        printf("Error: %s\n", serv->err());
        return -1;
    }

    printf("Listening to port %d\n", 8585);

    return serv->listen();
}