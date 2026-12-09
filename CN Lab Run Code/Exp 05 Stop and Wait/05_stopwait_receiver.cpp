// Exp 5: One-bit (Stop-and-Wait) ARQ RECEIVER over UDP. Run this first.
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

    int loseAck, count = 0, expected = 0;
    cout << "Which ACK to lose, counting from 0 (-1 = none): ";  cin >> loseAck;
    cout << "Receiver ready on port 4546\n";
    string msg;
    char buf[100];
    while (true) {
        socklen_t len = sizeof(from);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n <= 0) continue;
        buf[n] = 0;
        if (strcmp(buf, "END") == 0) break;

        int seq; char data;
        sscanf(buf, "FRAME %d %c", &seq, &data);
        if (seq == expected) {
            msg += data;
            expected = (expected + 1) % 2;
            cout << "Frame " << seq << " (" << data << ") accepted\n";
        } else cout << "Frame " << seq << " (" << data << ") DUPLICATE, discarded\n";

        if (count++ == loseAck) { cout << "   ACK " << expected << " sent ... LOST\n"; continue; }
        sprintf(buf, "ACK %d", expected);                 // ACK = next frame expected
        sendto(s, buf, strlen(buf), 0, (sockaddr*)&from, len);
        cout << "   ACK " << expected << " sent\n";
    }
    cout << "Message received: " << msg << "\n";
    closesocket(s);
    return 0;
}
