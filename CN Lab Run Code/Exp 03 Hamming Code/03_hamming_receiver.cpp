// Exp 3 (network part): Hamming RECEIVER = TCP server. Run this first.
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

int syndrome(string code) {            // code[1] is position 1
    int x = 0;
    for (size_t i = 1; i < code.size(); i++) if (code[i] == '1') x ^= i;
    return x;
}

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
    listen(s, 1);
    cout << "Receiver waiting on port 4545...\n";
    int c = accept(s, 0, 0);

    char buf[100];
    int n = recv(c, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { cout << "Nothing received\n"; return 1; }
    buf[n] = 0;
    string code = string("0") + buf;                 // add unused position 0
    cout << "Received code : " << buf << "\n";

    int pos = syndrome(code);
    string reply;
    if (pos == 0) reply = "No error";
    else if (pos < (int)code.size()) {
        code[pos] = (code[pos] == '0') ? '1' : '0';
        reply = "Error at position " + to_string(pos) + " corrected";
        cout << "Corrected code: " << code.substr(1) << "\n";
    } else reply = "More than one bit in error";

    string d;
    for (size_t i = 1; i < code.size(); i++) if ((i & (i - 1)) != 0) d += code[i];
    cout << reply << "\nData bits = " << d << ", character = " << (char)stoi(d, 0, 2) << "\n";
    send(c, reply.c_str(), reply.size(), 0);
    closesocket(c);
    closesocket(s);
    return 0;
}
