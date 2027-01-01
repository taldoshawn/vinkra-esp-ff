#ifndef TCP_SOCKET_CLIENT_H
#define TCP_SOCKET_CLIENT_H

#include "Const.h"

class SocketClient {
public:
    int sockfd;
    sockaddr_un addr_server;
    socklen_t addr_len;
    bool created;
    bool connected;

    SocketClient();

    bool Create();
    bool Connect();
    void Close();

    bool send(void *inData, size_t size);
    // Reads one length-prefixed message. Returns 0 on EOF/protocol error,
    // otherwise the message size (never above cap).
    size_t receive(void *outData, size_t cap);
};

#endif
