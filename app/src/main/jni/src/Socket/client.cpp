#include "client.h"
#include <stddef.h>
#include <string.h>

SocketClient::SocketClient() {
    sockfd = -1;
    created = false;
    connected = false;
    addr_len = 0;
}

bool SocketClient::Create() {
    if (sockfd >= 0) close(sockfd);
    sockfd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    created = sockfd >= 0;
    return created;
}

bool SocketClient::Connect() {
    if (sockfd < 0) return false;
    memset(&addr_server, 0, sizeof(addr_server));
    addr_server.sun_family = AF_UNIX;
    addr_server.sun_path[0] = '\0';
    size_t n = strlen(SOCKET_NAME);
    if (n > sizeof(addr_server.sun_path) - 2) n = sizeof(addr_server.sun_path) - 2;
    memcpy(addr_server.sun_path + 1, SOCKET_NAME, n);
    addr_len = (socklen_t)(offsetof(sockaddr_un, sun_path) + 1 + n);

    if (connect(sockfd, (sockaddr *)&addr_server, addr_len) < 0) {
        Close();
        return false;
    }
    connected = true;
    return true;
}

bool SocketClient::send(void *inData, size_t size) {
    if (!connected || sockfd < 0) return false;
    uint32_t length = htonl((uint32_t)size);
    const char *hdr = (const char *)&length;
    size_t hleft = sizeof(length);
    while (hleft) {
        ssize_t w = write(sockfd, hdr, hleft);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            Close();
            return false;
        }
        hdr += w;
        hleft -= (size_t)w;
    }
    const char *buf = (const char *)inData;
    size_t left = size;
    while (left) {
        ssize_t w = write(sockfd, buf, left);
        if (w < 0 && errno == EINTR) continue;
        if (w <= 0) {
            Close();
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

size_t SocketClient::receive(void *outData, size_t cap) {
    if (!connected || sockfd < 0) return 0;
    uint32_t length = 0;
    if (!ReadExact(sockfd, &length, sizeof(length))) {
        Close();
        return 0;
    }
    length = ntohl(length);
    if (length == 0 || length > cap) {
        Close();
        return 0;
    }
    if (!ReadExact(sockfd, outData, length)) {
        Close();
        return 0;
    }
    return length;
}

void SocketClient::Close() {
    connected = false;
    created = false;
    if (sockfd >= 0) {
        close(sockfd);
        sockfd = -1;
    }
}
