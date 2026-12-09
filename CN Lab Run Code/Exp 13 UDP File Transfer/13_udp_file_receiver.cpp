// Exp 13: UDP file RECEIVER. Keeps running and saves every file it gets. Run this first.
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

struct Packet { int seq; int len; char data[1024]; };     // len 0 = end of file

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in a = {}, from;
    a.sin_family = AF_INET;
    a.sin_port = htons(4546);
    a.sin_addr.s_addr = INADDR_ANY;
    if (::bind(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Bind failed\n"; return 1; }
    cout << "UDP receiver ready on port 4546 (Ctrl+C to stop)\n";

    Packet p; ofstream f; string name;
    int expected = 0; long total = 0;
    while (true) {
        socklen_t l = sizeof(from);
        if (recvfrom(s, (char*)&p, sizeof(p), 0, (sockaddr*)&from, &l) < 8) continue;
        int seq = ntohl(p.seq), len = ntohl(p.len);
        if (seq == expected && len >= 0 && len <= 1024) {
            expected++;
            if (seq == 0) {                               // packet 0 carries the file name
                name = "udp_" + string(p.data, len);
                f.open(name.c_str(), ios::binary);
                total = 0;
            } else if (len > 0) { f.write(p.data, len); total += len; }
            else {                                        // end of file
                f.close();
                cout << "Saved " << name << " (" << total << " bytes)\n";
                expected = 0;
            }
        }
        sendto(s, (char*)&p.seq, 4, 0, (sockaddr*)&from, l);   // ACK = same sequence number
    }
}
