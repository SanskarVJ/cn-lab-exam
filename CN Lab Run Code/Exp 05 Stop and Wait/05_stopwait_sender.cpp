// Exp 5: One-bit (Stop-and-Wait) ARQ SENDER over UDP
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
    string ip, msg; int lose;
    cout << "Receiver IP (127.0.0.1 if same PC): ";     cin >> ip;
    cout << "Message (each letter = one frame): ";      cin >> msg;
    cout << "Frame to lose, counting from 0 (-1 = none): "; cin >> lose;

    int s = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in r = {};
    r.sin_family = AF_INET;
    r.sin_port = htons(4546);
    r.sin_addr.s_addr = inet_addr(ip.c_str());

    char buf[100];
    for (int i = 0; i < (int)msg.size(); i++) {
        int seq = i % 2;                                  // only 0 and 1 are used
        while (true) {
            if (i == lose) {
                cout << "Frame " << seq << " (" << msg[i] << ") sent ... LOST on the way\n";
                lose = -1;                                // lose it only once
            } else {
                sprintf(buf, "FRAME %d %c", seq, msg[i]);
                sendto(s, buf, strlen(buf), 0, (sockaddr*)&r, sizeof(r));
                cout << "Frame " << seq << " (" << msg[i] << ") sent\n";
            }
            if (packetArrived(s, 2)) {
                int ack = -1, n = recvfrom(s, buf, sizeof(buf) - 1, 0, 0, 0);
                if (n <= 0) { cout << "Receiver not running\n"; return 1; }
                buf[n] = 0;
                sscanf(buf, "ACK %d", &ack);
                cout << "   ACK " << ack << " received\n";
                if (ack == (seq + 1) % 2) break;          // go to the next frame
            } else cout << "   TIMEOUT, sending frame " << seq << " again\n";
        }
    }
    sendto(s, "END", 3, 0, (sockaddr*)&r, sizeof(r));
    cout << "All frames delivered\n";
    closesocket(s);
    return 0;
}
