#pragma once
#include "Socket/client.h"
#include "Shared.h"
#include <cstring>
#include <mutex>

static SocketClient client;
static std::recursive_mutex g_ipcMutex;

static int startClient();
static bool isConnected();
static void stopClient();
static bool initServer();
static bool stopServer();

static void SendBool(int32_t number, bool ftr) {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    if (!isConnected()) return;
    Request request{number, ftr, 0, 0, 0};
    if (client.send((void*)&request, sizeof(request))) {
        Response response{};
        client.receive((void*)&response, sizeof(response));
    }
}

static void SendInt(int32_t number, int32_t value) {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    if (!isConnected()) return;
    Request request{number, true, value, 0, 0};
    if (client.send((void*)&request, sizeof(request))) {
        Response response{};
        client.receive((void*)&response, sizeof(response));
    }
}

static void SendFloat(int32_t number, float value) {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    if (!isConnected()) return;
    int32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    Request request{number, true, bits, 0, 0};
    if (client.send((void*)&request, sizeof(request))) {
        Response response{};
        client.receive((void*)&response, sizeof(response));
    }
}

static Response getData(int screenWidth, int screenHeight) {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    Response response{};
    response.Success = false;
    if (!isConnected()) return response;
    Request request{Mode::EspMode, true, 0, screenWidth, screenHeight};
    if (client.send((void*)&request, sizeof(request))) {
        size_t length = client.receive((void*)&response, sizeof(response));
        if (length == sizeof(response)) return response;
    }
    response.Success = false;
    return response;
}

static int startClient() {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    client = SocketClient();
    if (!client.Create()) return -1;
    if (!client.Connect()) return -1;
    if (!initServer()) return -1;
    return 0;
}

static bool isConnected() {
    return client.connected;
}

static bool initServer() {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    Request request{Mode::InitMode, true, 0, 0, 0};
    if (client.send((void*)&request, sizeof(request))) {
        Response response{};
        size_t length = client.receive((void*)&response, sizeof(response));
        if (length == sizeof(response)) return response.Success;
    }
    return false;
}

static bool stopServer() {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    Request request{Mode::StopMode, false, 0, 0, 0};
    if (client.send((void*)&request, sizeof(request))) {
        Response response{};
        size_t length = client.receive((void*)&response, sizeof(response));
        if (length == sizeof(response)) return response.Success;
    }
    return false;
}

static void stopClient() {
    std::lock_guard<std::recursive_mutex> lock(g_ipcMutex);
    if (isConnected()) {
        stopServer();
    }
    client.Close();
}
