// Exp 4 (network part): CRC RECEIVER = TCP server. Run this first.
#include <iostream>
#include <string>
#include <sstream>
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

string divide(string bits, string gen) {
    int g = gen.size();
    for (size_t i = 0; i + g <= bits.size(); i++)
        if (bits[i] == '1')
            for (int j = 0; j < g; j++) bits[i+j] = (bits[i+j] == gen[j]) ? '0' : '1';
    return bits.substr(bits.size() - (g - 1));
}
bool isZero(string s) { return s.find('1') == string::npos; }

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

    char buf[500];
    int n = recv(c, buf, sizeof(buf) - 1, 0);
    if (n <= 0) { cout << "Nothing received\n"; return 1; }
    buf[n] = 0;
    string frame, gen, reply;
    stringstream(buf) >> frame >> gen;               // "frame generator"
    string rem = divide(frame, gen);
    cout << "Received frame: " << frame << "\nGenerator     : " << gen
         << "\nRemainder     : " << rem << "\n";

    if (isZero(rem)) reply = "No error, frame accepted";
    else {
        int count = 0, pos = 0;
        for (size_t i = 0; i < frame.size(); i++) {  // flip one bit at a time
            string t = frame;
            t[i] = (t[i] == '0') ? '1' : '0';
            if (isZero(divide(t, gen))) { count++; pos = i + 1; }
        }
        if (count == 1) {
            frame[pos-1] = (frame[pos-1] == '0') ? '1' : '0';
            reply = "Error detected, bit " + to_string(pos) + " corrected";
            cout << "Corrected     : " << frame << "\n";
        } else reply = "Error detected, please retransmit";
    }
    cout << reply << "\n";
    send(c, reply.c_str(), reply.size(), 0);
    closesocket(c);
    closesocket(s);
    return 0;
}
