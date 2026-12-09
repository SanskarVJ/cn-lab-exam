// Exp 7: Selective Repeat ARQ RECEIVER over UDP. Run this first.
#include <iostream>
#include <string>
#include <set>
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

    int N, base = 0;
    cout << "Window size N (same as sender): ";  cin >> N;
    cout << "Receiver ready on port 4546\n";
    set<int> buffer;                                      // frames that came out of order
    char buf[100];
    while (true) {
        socklen_t len = sizeof(from);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n <= 0) continue;
        buf[n] = 0;
        if (strcmp(buf, "END") == 0) break;

        int seq;
        sscanf(buf, "FRAME %d", &seq);
        if (seq >= base + N) continue;                    // outside the window, ignore
        if (seq < base) cout << "Frame " << seq << " duplicate\n";
        else {
            buffer.insert(seq);
            if (seq != base) cout << "Frame " << seq << " out of order, BUFFERED\n";
            while (buffer.count(base)) {                  // deliver in order
                cout << "Frame " << base << " delivered\n";
                buffer.erase(base);
                base++;
            }
        }
        sprintf(buf, "ACK %d", seq);                      // ACK for this frame only
        sendto(s, buf, strlen(buf), 0, (sockaddr*)&from, len);
        cout << "   ACK " << seq << " sent\n";
    }
    cout << "Total frames delivered: " << base << "\n";
    closesocket(s);
    return 0;
}
