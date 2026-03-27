#include "http_utils.h"
#include <sstream>

struct ThreadArgs {
    SOCKET client_sock;
    int port;
};

DWORD WINAPI handle_client(LPVOID lpParam) {
    ThreadArgs* args = (ThreadArgs*)lpParam;
    SOCKET client_sock = args->client_sock;
    int port = args->port;
    delete args;

    char buffer[4096];
    int bytes_received = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received > 0) {
        buffer[bytes_received] = '\0';
        cout << "[Backend " << port << "] Received request.\n";

        // Create a simple HTTP response
        string body = "Hello from Backend Server running on port " + to_string(port) + "\n";
        ostringstream response;
        response << "HTTP/1.1 200 OK\r\n"
                 << "Content-Type: text/plain\r\n"
                 << "Content-Length: " << body.length() << "\r\n"
                 << "Connection: close\r\n\r\n"
                 << body;

        send_all(client_sock, response.str().c_str(), response.str().length());
    }
    closesocket(client_sock);
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <port>\n";
        return 1;
    }

    int port = stoi(argv[1]);
    WinsockContext ws_ctx;

    SOCKET listen_sock = create_bind_listen(port);
    if (listen_sock == INVALID_SOCKET) return 1;

    cout << "Backend Server listening on port " << port << "...\n";

    while (true) {
        SOCKET client_sock = accept(listen_sock, NULL, NULL);
        if (client_sock == INVALID_SOCKET) continue;

        ThreadArgs* args = new ThreadArgs{client_sock, port};
        HANDLE hThread = CreateThread(NULL, 0, handle_client, args, 0, NULL);
        if (hThread) CloseHandle(hThread);
    }

    closesocket(listen_sock);
    return 0;
}
