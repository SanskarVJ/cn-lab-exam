// Exp 10a: TCP SERVER, say hello to each other. Run this first.
#include <iostream>
#include <string>
#include <cstring>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <sys/socket.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #define closesocket close
#endif
using namespace std;

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    int s = socket(AF_INET, SOCK_STREAM, 0);                  // 1. socket
    sockaddr_in a = {};
    a.sin_family = AF_INET;                                   //    IPv4
    a.sin_port = htons(4545);                                 //    port number
    a.sin_addr.s_addr = INADDR_ANY;                           //    any IP of this PC
#ifndef _WIN32
    int on = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));   // Linux: run again at once
#endif
    if (::bind(s, (sockaddr*)&a, sizeof(a)) < 0) {            // 2. bind
        cout << "Bind failed\n"; return 1;
    }
    listen(s, 5);                                             // 3. listen
    cout << "Server waiting on port 4545...\n";

    sockaddr_in from;
    socklen_t len = sizeof(from);
    int c = accept(s, (sockaddr*)&from, &len);                // 4. accept
    cout << "Connected to " << inet_ntoa(from.sin_addr) << "\n";

    char buf[1024];
    int n = recv(c, buf, sizeof(buf) - 1, 0);                 // 5. recv
    if (n > 0) { buf[n] = 0; cout << "Client says: " << buf << "\n"; }
    string msg = "Hello Client, this is the Server";
    send(c, msg.c_str(), msg.size(), 0);                      // 6. send

    closesocket(c);                                           // 7. close
    closesocket(s);
    return 0;
}
