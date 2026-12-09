// Exp 4 (network part): CRC SENDER = TCP client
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

string divide(string bits, string gen) {
    int g = gen.size();
    for (size_t i = 0; i + g <= bits.size(); i++)
        if (bits[i] == '1')
            for (int j = 0; j < g; j++) bits[i+j] = (bits[i+j] == gen[j]) ? '0' : '1';
    return bits.substr(bits.size() - (g - 1));
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip, data, gen; int e;
    cout << "Receiver IP (127.0.0.1 if same PC): ";  cin >> ip;
    cout << "Data bits : ";                          cin >> data;
    cout << "Generator : ";                          cin >> gen;
    string crc = divide(data + string(gen.size() - 1, '0'), gen);
    string frame = data + crc;
    cout << "CRC       : " << crc << "\nFrame     : " << frame << "\n";
    cout << "Position to corrupt (0 = none): ";      cin >> e;
    if (e >= 1 && e <= (int)frame.size()) frame[e-1] = (frame[e-1] == '0') ? '1' : '0';

    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Connect failed\n"; return 1; }
    string msg = frame + " " + gen;
    send(s, msg.c_str(), msg.size(), 0);
    cout << "Sent      : " << msg << "\n";
    char buf[100];
    int n = recv(s, buf, sizeof(buf) - 1, 0);
    if (n > 0) { buf[n] = 0; cout << "Receiver says: " << buf << "\n"; }
    closesocket(s);
    return 0;
}
