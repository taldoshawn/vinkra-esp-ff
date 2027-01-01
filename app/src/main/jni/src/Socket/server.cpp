#include "server.h"
#include <stddef.h>
#include <string.h>

SocketServer::SocketServer() {
    listenfd = -1;
    acceptfd = -1;
    isCreated = false;
    addr_len = 0;
}

bool SocketServer::Create() {
    listenfd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    isCreated = listenfd >= 0;
    return isCreated;
}

bool SocketServer::Bind() {
    memset(socket_name, 0, sizeof(socket_name));
    memset(&addr_server, 0, sizeof(addr_server));
    addr_server.sun_family = AF_UNIX;
    addr_server.sun_path[0] = '\0';
    size_t n = strlen(SOCKET_NAME);
    if (n > sizeof(socket_name) - 2) n = sizeof(socket_name) - 2;
    memcpy(socket_name, SOCKET_NAME, n);
    memcpy(addr_server.sun_path + 1, SOCKET_NAME, n);
    addr_len = (socklen_t)(offsetof(sockaddr_un, sun_path) + 1 + n);

    if (bind(listenfd, (sockaddr *)&addr_server, addr_len) < 0) {
        Close();
        return false;
    }
    return true;
}

bool SocketServer::Listen() {
    if (listen(listenfd, BACKLOG) < 0) {
        Close();
        return false;
    }
    return true;
}

bool SocketServer::Accept() {
    if (acceptfd >= 0) return true;
    do {
        acceptfd = accept4(listenfd, nullptr, nullptr, SOCK_CLOEXEC);
    } while (acceptfd < 0 && errno == EINTR);
    return acceptfd >= 0;
}

bool SocketServer::send(void *inData, size_t size) {
    if (acceptfd < 0) return false;
    uint32_t length = htonl((uint32_t)size);
    const char *hdr = (const char *)&length;
    size_t hleft = sizeof(length);
    while (hleft) {
        ssize_t w = write(acceptfd, hdr, hleft);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            CloseClient();
            return false;
        }
        hdr += w;
        hleft -= (size_t)w;
    }
    const char *buf = (const char *)inData;
    size_t left = size;
    while (left) {
        ssize_t w = write(acceptfd, buf, left);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            CloseClient();
            return false;
        }
        buf += w;
        left -= (size_t)w;
    }
    return true;
}

static bool ReadExact(int fd, void *out, size_t size) {
    char *buf = (char *)out;
    size_t left = size;
    while (left) {
        ssize_t r = read(fd, buf, left);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return false;
        buf += r;
        left -= (size_t)r;
    }
    return true;
}

size_t SocketServer::receive(void *outData, size_t cap) {
    if (acceptfd < 0) return 0;
    uint32_t length = 0;
    if (!ReadExact(acceptfd, &length, sizeof(length))) {
        CloseClient();
        return 0;
    }
    length = ntohl(length);
    if (length == 0 || length > cap) {
        CloseClient();
        return 0;
    }
    if (!ReadExact(acceptfd, outData, length)) {
        CloseClient();
        return 0;
    }
    return length;
}

void SocketServer::CloseClient() {
    if (acceptfd >= 0) {
        close(acceptfd);
        acceptfd = -1;
    }
}

void SocketServer::Close() {
    CloseClient();
    if (listenfd >= 0) {
        close(listenfd);
        listenfd = -1;
    }
    isCreated = false;
}
