// Exp 6: Go-Back-N ARQ SENDER over UDP
#include <iostream>
#include <string>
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
    int base = 0;                    // oldest frame that is not acknowledged
    int next = 0;                    // next frame to send
    while (base < total) {
        while (next < base + N && next < total) {         // send while window has room
            if (next == lose) {
                cout << "Frame " << next << " sent ... LOST on the way\n";
                lose = -1;
            } else {
                sprintf(buf, "FRAME %d", next);
                sendto(s, buf, strlen(buf), 0, (sockaddr*)&r, sizeof(r));
                cout << "Frame " << next << " sent\n";
            }
            next++;
        }
        if (packetArrived(s, 2)) {
            int ack = 0, n = recvfrom(s, buf, sizeof(buf) - 1, 0, 0, 0);
            if (n <= 0) { cout << "Receiver not running\n"; return 1; }
            buf[n] = 0;
            sscanf(buf, "ACK %d", &ack);                  // cumulative: all before ack are OK
            cout << "   ACK " << ack << " received\n";
            if (ack > base) base = ack;                   // slide the window
        } else {
            cout << "   TIMEOUT, go back to frame " << base << "\n";
            next = base;                                  // resend the whole window
        }
    }
    sendto(s, "END", 3, 0, (sockaddr*)&r, sizeof(r));
    cout << "All frames delivered\n";
    closesocket(s);
    return 0;
}
