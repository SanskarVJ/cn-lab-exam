// Exp 18: TCP chat CLIENT. Main thread sends, second thread receives.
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
    char buf[1024]; int n;
    while ((n = recv(s, buf, sizeof(buf) - 1, 0)) > 0) {
        buf[n] = 0;
        cout << buf << endl;
    }
    return 0;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip, name, line;
    cout << "Server IP (127.0.0.1 if same PC): ";  getline(cin, ip);
    cout << "Your name: ";                         getline(cin, name);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Connect failed\n"; return 1; }
    send(s, name.c_str(), name.size(), 0);

    startThread(receive, s);                           // receiving runs in parallel
    cout << "Start typing (bye to stop)" << endl;
    while (getline(cin, line) && line != "bye")
        if (!line.empty()) send(s, line.c_str(), line.size(), 0);
    closesocket(s);
    exit(0);                                           // also ends the receiving thread
}
