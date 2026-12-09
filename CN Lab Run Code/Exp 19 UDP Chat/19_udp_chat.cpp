// Exp 19: UDP multithreaded chat. Run the SAME program on both machines (peer to peer).
#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #define THREAD DWORD WINAPI
  void startThread(DWORD (WINAPI *f)(void*), int s) { CreateThread(0, 0, f, (void*)(size_t)s, 0, 0); }
#else
  #include <sys/socket.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <pthread.h>
  #define closesocket close
  #define THREAD void*
  void startThread(void* (*f)(void*), int s) { pthread_t t; pthread_create(&t, 0, f, (void*)(size_t)s); pthread_detach(t); }
#endif
using namespace std;

THREAD receive(void* p) {
    int s = (int)(size_t)p;
    char buf[1024];
    sockaddr_in from;
    while (true) {
        socklen_t len = sizeof(from);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n <= 0) continue;
        buf[n] = 0;
        cout << inet_ntoa(from.sin_addr) << ":" << ntohs(from.sin_port) << " says: " << buf << endl;
    }
    return 0;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    int myPort, peerPort; string ip, line;
    cout << "My port (like 5001): ";                 cin >> myPort;
    cout << "Friend's IP (127.0.0.1 if same PC): ";  cin >> ip;
    cout << "Friend's port (like 5002): ";           cin >> peerPort;
    cin.ignore();

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in me = {}, peer = {};
    me.sin_family = peer.sin_family = AF_INET;
    me.sin_port = htons(myPort);
    me.sin_addr.s_addr = INADDR_ANY;
    peer.sin_port = htons(peerPort);
    peer.sin_addr.s_addr = inet_addr(ip.c_str());
    if (::bind(s, (sockaddr*)&me, sizeof(me)) < 0) { cout << "Port already in use\n"; return 1; }

    startThread(receive, s);                           // receiving runs in parallel
    cout << "Start typing (bye to stop)" << endl;
    while (getline(cin, line)) {
        if (line.empty()) continue;
        sendto(s, line.c_str(), line.size(), 0, (sockaddr*)&peer, sizeof(peer));
        if (line == "bye") break;
    }
    exit(0);
}
