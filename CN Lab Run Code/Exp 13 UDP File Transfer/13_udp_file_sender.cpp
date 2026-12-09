// Exp 13: UDP file SENDER (script, text, audio, video). Stop-and-wait makes UDP reliable.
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

int s;
sockaddr_in r = {};

// send one packet and repeat it until its ACK comes
bool sendPacket(Packet &p, int seq, int len) {
    p.seq = htonl(seq);
    p.len = htonl(len);
    for (int attempt = 0; attempt < 10; attempt++) {
        sendto(s, (char*)&p, 8 + len, 0, (sockaddr*)&r, sizeof(r));
        fd_set f; FD_ZERO(&f); FD_SET(s, &f);
        timeval t; t.tv_sec = 1; t.tv_usec = 0;
        while (select(s + 1, &f, 0, 0, &t) > 0) {
            int ack = -1;
            if (recvfrom(s, (char*)&ack, 4, 0, 0, 0) == 4 && (int)ntohl(ack) == seq) return true;
            FD_ZERO(&f); FD_SET(s, &f);
        }
        cout << "Timeout, packet " << seq << " sent again\n";
    }
    return false;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip, path;
    cout << "Receiver IP (127.0.0.1 if same PC): ";
    getline(cin, ip);
    s = socket(AF_INET, SOCK_DGRAM, 0);
    r.sin_family = AF_INET;
    r.sin_port = htons(4546);
    r.sin_addr.s_addr = inet_addr(ip.c_str());

    while (true) {
        cout << "File to send (exit to stop): ";
        if (!getline(cin, path) || path == "exit") break;
        ifstream f(path.c_str(), ios::binary);
        if (!f) { cout << "File not found\n"; continue; }

        Packet p; int seq = 0; long total = 0; bool ok;
        string name = path.substr(path.find_last_of("/\\") + 1).substr(0, 200);
        memcpy(p.data, name.c_str(), name.size());
        ok = sendPacket(p, seq++, name.size());                       // packet 0 = file name
        while (ok && (f.read(p.data, 1024) || f.gcount() > 0)) {
            total += f.gcount();
            ok = sendPacket(p, seq++, f.gcount());                    // data
        }
        if (ok) ok = sendPacket(p, seq++, 0);                         // end of file
        if (ok) cout << "Sent " << name << ": " << total << " bytes in " << seq << " packets\n";
        else cout << "No reply from receiver\n";
    }
    closesocket(s);
    return 0;
}
