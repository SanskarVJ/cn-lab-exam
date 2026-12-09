// Exp 11: TCP calculator CLIENT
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
    string ip, line;
    cout << "Server IP (127.0.0.1 if same PC): ";
    getline(cin, ip);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Connect failed\n"; return 1; }

    cout << "Arithmetic: 12 + 5     Trigonometry (degrees): sin 30     Stop: exit\n";
    char buf[200];
    while (true) {
        cout << "> ";
        if (!getline(cin, line) || line == "exit") break;
        if (line.empty()) continue;
        send(s, line.c_str(), line.size(), 0);
        int n = recv(s, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        buf[n] = 0;
        cout << buf << "\n";
    }
    closesocket(s);
    return 0;
}
