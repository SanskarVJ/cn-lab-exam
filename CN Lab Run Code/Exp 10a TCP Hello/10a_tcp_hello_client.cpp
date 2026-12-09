// Exp 10a: TCP CLIENT, say hello to each other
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
    string ip;
    cout << "Server IP (127.0.0.1 if same PC): ";
    cin >> ip;

    int s = socket(AF_INET, SOCK_STREAM, 0);                  // 1. socket
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);                                 //    server's port
    a.sin_addr.s_addr = inet_addr(ip.c_str());                //    server's IP
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) {           // 2. connect
        cout << "Connect failed. Is the server running?\n"; return 1;
    }
    string msg = "Hello Server, this is the Client";
    send(s, msg.c_str(), msg.size(), 0);                      // 3. send

    char buf[1024];
    int n = recv(s, buf, sizeof(buf) - 1, 0);                 // 4. recv
    if (n > 0) { buf[n] = 0; cout << "Server says: " << buf << "\n"; }
    closesocket(s);                                           // 5. close
    return 0;
}
