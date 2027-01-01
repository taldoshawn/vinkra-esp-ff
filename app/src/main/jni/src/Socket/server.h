#ifndef TCP_SOCKET_SERVER_H
#define TCP_SOCKET_SERVER_H

#include "Const.h"

class SocketServer {
public:
    int listenfd;
    int acceptfd;
    bool isCreated;
    sockaddr_un addr_server;
    socklen_t addr_len;
    char socket_name[108];

    SocketServer();

    bool Create();
    bool Bind();
    bool Listen();
    bool Accept();
    bool send(void *inData, size_t size);
    // Reads one length-prefixed message. Returns 0 on EOF/protocol error,
    // otherwise the message size (never above cap).
    size_t receive(void *outData, size_t cap);
    void CloseClient();
    void Close();
};

#endif
