// Exp 16: DNS lookup. Name -> IP (forward) and IP -> name (reverse)
#define _WIN32_WINNT 0x0501        // old MinGW needs this for getaddrinfo
#include <iostream>
#include <string>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <sys/socket.h>
  #include <arpa/inet.h>
  #include <netdb.h>
#endif
#include <cstring>
using namespace std;

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    int ch; string in;
    while (true) {
        cout << "\n1. URL to IP\n2. IP to URL\n0. Exit\nChoice: ";
        if (!(cin >> ch) || ch == 0) break;
        if (ch == 1) {
            cout << "Enter URL (like www.google.com): ";
            cin >> in;
            addrinfo hints = {}, *res;
            hints.ai_family = AF_INET;                       // IPv4 addresses only
            hints.ai_socktype = SOCK_STREAM;
            if (getaddrinfo(in.c_str(), 0, &hints, &res) != 0) { cout << "Name not found\n"; continue; }
            for (addrinfo *p = res; p != 0; p = p->ai_next)  // one name can have many IPs
                cout << "IP address: " << inet_ntoa(((sockaddr_in*)p->ai_addr)->sin_addr) << "\n";
            freeaddrinfo(res);
        } else {
            cout << "Enter IP (like 8.8.8.8): ";
            cin >> in;
            sockaddr_in a = {};
            a.sin_family = AF_INET;
            a.sin_addr.s_addr = inet_addr(in.c_str());
            char host[1025];
            if (getnameinfo((sockaddr*)&a, sizeof(a), host, sizeof(host), 0, 0, NI_NAMEREQD) != 0)
                cout << "No name (PTR record) for this IP\n";
            else cout << "Host name: " << host << "\n";
        }
    }
    return 0;
}
