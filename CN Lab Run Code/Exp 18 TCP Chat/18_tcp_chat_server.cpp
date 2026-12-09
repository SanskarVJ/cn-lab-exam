// Exp 18: TCP multithreaded chat SERVER. One thread for every client. Run this first.
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  #define THREAD DWORD WINAPI
  void startThread(DWORD (WINAPI *f)(void*), int s) { CreateThread(0, 0, f, (void*)(size_t)s, 0, 0); }
  CRITICAL_SECTION m;                      // lock: only one thread may use the list at a time
  #define LOCK   EnterCriticalSection(&m)
  #define UNLOCK LeaveCriticalSection(&m)
#else
  #include <sys/socket.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <pthread.h>
  #define closesocket close
  #define THREAD void*
  void startThread(void* (*f)(void*), int s) { pthread_t t; pthread_create(&t, 0, f, (void*)(size_t)s); pthread_detach(t); }
  pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
  #define LOCK   pthread_mutex_lock(&m)
  #define UNLOCK pthread_mutex_unlock(&m)
#endif
using namespace std;

vector<int> clients;

void sendToOthers(string msg, int me) {
    LOCK;
    for (int c : clients)
        if (c != me) send(c, msg.c_str(), msg.size(), 0);
    UNLOCK;
}

THREAD handleClient(void* p) {                         // runs once for every client
    int c = (int)(size_t)p;
    char buf[1024];
    int n = recv(c, buf, sizeof(buf) - 1, 0);          // first message = name
    if (n > 0) {
        buf[n] = 0;
        string name = buf;
        cout << name << " joined" << endl;
        sendToOthers(name + " joined the chat", c);
        while ((n = recv(c, buf, sizeof(buf) - 1, 0)) > 0) {
            buf[n] = 0;
            cout << name << ": " << buf << endl;
            sendToOthers(name + ": " + buf, c);
        }
        cout << name << " left" << endl;
        sendToOthers(name + " left the chat", c);
    }
    LOCK;
    for (size_t i = 0; i < clients.size(); i++)
        if (clients[i] == c) { clients.erase(clients.begin() + i); break; }
    UNLOCK;
    closesocket(c);
    return 0;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
    InitializeCriticalSection(&m);
#endif
    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = INADDR_ANY;
#ifndef _WIN32
    int on = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));   // Linux: run again at once
#endif
    if (::bind(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Bind failed\n"; return 1; }
    listen(s, 5);
    cout << "Chat server running on port 4545" << endl;
    while (true) {
        int c = accept(s, 0, 0);
        if (c < 0) continue;
        LOCK; clients.push_back(c); UNLOCK;
        startThread(handleClient, c);                  // new thread for this client
    }
}
