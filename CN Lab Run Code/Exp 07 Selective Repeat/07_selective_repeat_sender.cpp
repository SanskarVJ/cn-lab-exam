// Exp 7: Selective Repeat ARQ SENDER over UDP
#include <iostream>
#include <string>
#include <vector>
#include <cstdio>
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

// wait up to sec seconds for a packet; returns true if one has arrived
bool packetArrived(int s, int sec) {
    fd_set f; FD_ZERO(&f); FD_SET(s, &f);
    timeval t; t.tv_sec = sec; t.tv_usec = 0;
    return select(s + 1, &f, 0, 0, &t) > 0;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip; int total, N, lose;
    cout << "Receiver IP (127.0.0.1 if same PC): ";  cin >> ip;
    cout << "Number of frames: ";                    cin >> total;
    cout << "Window size N: ";                       cin >> N;
    cout << "Frame to lose (-1 = none): ";           cin >> lose;

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in r = {};
    r.sin_family = AF_INET;
    r.sin_port = htons(4546);
    r.sin_addr.s_addr = inet_addr(ip.c_str());

    char buf[100];
    vector<bool> acked(total, false), sent(total, false);
    int base = 0;
    while (base < total) {
        for (int i = base; i < base + N && i < total; i++) {
            if (sent[i]) continue;                        // already sent, waiting for its ACK
            if (i == lose) {
                cout << "Frame " << i << " sent ... LOST on the way\n";
                lose = -1;
            } else {
                sprintf(buf, "FRAME %d", i);
                sendto(s, buf, strlen(buf), 0, (sockaddr*)&r, sizeof(r));
                cout << "Frame " << i << " sent\n";
            }
            sent[i] = true;
        }
        if (packetArrived(s, 2)) {
            int ack = -1, n = recvfrom(s, buf, sizeof(buf) - 1, 0, 0, 0);
            if (n <= 0) { cout << "Receiver not running\n"; return 1; }
            buf[n] = 0;
            sscanf(buf, "ACK %d", &ack);                  // individual ACK
            cout << "   ACK " << ack << " received\n";
            if (ack >= 0 && ack < total) acked[ack] = true;
            while (base < total && acked[base]) base++;   // slide over ACKed frames
        } else {
            for (int i = base; i < base + N && i < total; i++)
                if (!acked[i]) {
                    cout << "   TIMEOUT for frame " << i << ", resend only this frame\n";
                    sent[i] = false;
                }
        }
    }
    sendto(s, "END", 3, 0, (sockaddr*)&r, sizeof(r));
    cout << "All frames delivered\n";
    closesocket(s);
    return 0;
}
