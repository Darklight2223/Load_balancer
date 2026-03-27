#include "http_utils.h"
#include <vector>
#include <atomic>

struct Backend {
    string ip;
    int port;
};

vector<Backend> backends = {
    {"127.0.0.1", 8081},
    {"127.0.0.1", 8082},
    {"127.0.0.1", 8083}
};

atomic<int> current_backend_idx(0);

Backend get_next_backend() {
    int idx = current_backend_idx.fetch_add(1) % backends.size();
    return backends[idx];
}

DWORD WINAPI proxy_connection(LPVOID lpParam) {
    SOCKET client_sock = (SOCKET)lpParam;
    Backend target = get_next_backend();
    cout << "[Load Balancer] Routing request to " << target.ip << ":" << target.port << "\n";

    SOCKET target_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (target_sock == INVALID_SOCKET) {
        closesocket(client_sock);
        return 0;
    }

    sockaddr_in target_addr;
    target_addr.sin_family = AF_INET;
    target_addr.sin_port = htons(target.port);
    target_addr.sin_addr.s_addr = inet_addr(target.ip.c_str());

    if (connect(target_sock, (sockaddr*)&target_addr, sizeof(target_addr)) == SOCKET_ERROR) {
        cerr << "[Load Balancer] Failed to connect to backend " << target.port << "\n";
        string err_resp = "HTTP/1.1 502 Bad Gateway\r\nConnection: close\r\n\r\nBackend unavailable.";
        send_all(client_sock, err_resp.c_str(), err_resp.length());
        closesocket(client_sock);
        closesocket(target_sock);
        return 0;
    }

    // Forward request from client to target
    char buffer[8192];
    int bytes_received = recv(client_sock, buffer, sizeof(buffer), 0);
    if (bytes_received > 0) {
        send_all(target_sock, buffer, bytes_received);

        // Forward response from target to client
        while ((bytes_received = recv(target_sock, buffer, sizeof(buffer), 0)) > 0) {
            send_all(client_sock, buffer, bytes_received);
        }
    }

    closesocket(target_sock);
    closesocket(client_sock);
    return 0;
}

int main() {
    WinsockContext ws_ctx;
    int lb_port = 8080;

    SOCKET listen_sock = create_bind_listen(lb_port);
    if (listen_sock == INVALID_SOCKET) return 1;

    cout << "Load Balancer listening on port " << lb_port << "...\n";
    cout << "Configured " << backends.size() << " backends (Round-Robin).\n";

    while (true) {
        SOCKET client_sock = accept(listen_sock, NULL, NULL);
        if (client_sock == INVALID_SOCKET) continue;

        HANDLE hThread = CreateThread(NULL, 0, proxy_connection, (LPVOID)client_sock, 0, NULL);
        if (hThread) CloseHandle(hThread);
    }

    closesocket(listen_sock);
    return 0;
}
