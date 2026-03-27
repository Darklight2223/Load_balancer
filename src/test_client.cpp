#include "http_utils.h"
using namespace std;

DWORD WINAPI send_request(LPVOID lpParam) {
    int req_id = (int)(intptr_t)lpParam;
    WinsockContext ws_ctx; // Each thread gets its initialization just in case

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Request " << req_id << " failed to connect to Load Balancer.\n";
        closesocket(sock);
        return 0;
    }

    string request = "GET / HTTP/1.1\r\nHost: 127.0.0.1:8080\r\nConnection: close\r\n\r\n";
    send_all(sock, request.c_str(), request.length());

    char buffer[4096];
    int bytes_received = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        // Extract the last line (the actual body content)
        string resp(buffer);
        size_t last_newline = resp.find_last_of('\n');
        string body = resp.substr(last_newline + 1);
        if (body.empty() && last_newline > 0) {
            body = resp.substr(resp.find_last_of('\n', last_newline - 1) + 1);
        }
        cout << "Request " << req_id << " received: " << body;
    }

    closesocket(sock);
    return 0;
}

int main() {
    WinsockContext ws_ctx;
    const int NUM_REQUESTS = 6;
    vector<HANDLE> threads;

    cout << "Sending " << NUM_REQUESTS << " concurrent requests to Load Balancer...\n";

    for (int i = 1; i <= NUM_REQUESTS; ++i) {
        HANDLE hThread = CreateThread(NULL, 0, send_request, (LPVOID)(intptr_t)i, 0, NULL);
        if (hThread) {
            threads.push_back(hThread);
        }
    }

    // Wait for all threads to finish
    if (!threads.empty()) {
        WaitForMultipleObjects((DWORD)threads.size(), threads.data(), TRUE, INFINITE);
        for (HANDLE h : threads) {
            CloseHandle(h);
        }
    }

    cout << "Testing completed.\n";
    return 0;
}
