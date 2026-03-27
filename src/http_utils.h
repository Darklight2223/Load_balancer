#pragma once

// Define Windows version to Vista (0x0600) to enable inet_pton
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using namespace std;

class WinsockContext {
public:
    WinsockContext() {
        WSADATA wsaData;
        int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
        if (result != 0) {
            cerr << "WSAStartup failed: " << result << endl;
            exit(1);
        }
    }
    ~WinsockContext() {
        WSACleanup();
    }
};

SOCKET create_bind_listen(int port) {
    SOCKET listen_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_sock == INVALID_SOCKET) {
        cerr << "Socket creation failed" << endl;
        return INVALID_SOCKET;
    }

    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(listen_sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Bind failed on port " << port << endl;
        closesocket(listen_sock);
        return INVALID_SOCKET;
    }

    if (listen(listen_sock, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "Listen failed" << endl;
        closesocket(listen_sock);
        return INVALID_SOCKET;
    }

    return listen_sock;
}

bool send_all(SOCKET s, const char* buf, int len) {
    int total = 0;
    int bytesleft = len;
    int n;
    while (total < len) {
        n = send(s, buf + total, bytesleft, 0);
        if (n == SOCKET_ERROR) {
            break;
        }
        total += n;
        bytesleft -= n;
    }
    return n != SOCKET_ERROR;
}
