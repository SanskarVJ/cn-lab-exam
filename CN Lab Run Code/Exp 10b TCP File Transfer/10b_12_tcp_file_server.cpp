// Exp 10b and 12: TCP file RECEIVER (server). Works for text, audio and video. Run this first.
#include <iostream>
#include <fstream>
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
    cout << "File server waiting on port 4545...\n";
    int c = accept(s, 0, 0);

    char name[256];                                      // first 256 bytes = file name
    int got = 0, n;
    while (got < 256 && (n = recv(c, name + got, 256 - got, 0)) > 0) got += n;
    if (got < 256) { cout << "File name not received\n"; return 1; }
    name[255] = 0;

    string out = string("received_") + name;
    ofstream f(out.c_str(), ios::binary);                // binary mode: needed for audio/video
    char buf[4096];
    long total = 0;
    while ((n = recv(c, buf, sizeof(buf), 0)) > 0) {     // 0 = client has finished sending
        f.write(buf, n);
        total += n;
    }
    f.close();
    cout << "Saved " << out << " (" << total << " bytes)\n";
    string reply = "Server received " + to_string(total) + " bytes";
    send(c, reply.c_str(), reply.size(), 0);
    closesocket(c);
    closesocket(s);
    return 0;
}
