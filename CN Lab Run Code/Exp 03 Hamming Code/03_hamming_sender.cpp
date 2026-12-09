// Exp 3 (network part): Hamming SENDER = TCP client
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

int syndrome(string code) {
    int x = 0;
    for (size_t i = 1; i < code.size(); i++) if (code[i] == '1') x ^= i;
    return x;
}
string encode(string data) {
    int m = data.size(), r = 0, j = 0;
    while ((1 << r) < m + r + 1) r++;
    string code(m + r + 1, '0');
    for (int i = 1; i <= m + r; i++) if ((i & (i - 1)) != 0) code[i] = data[j++];
    int x = syndrome(code);
    for (int k = 0; k < r; k++) if (x & (1 << k)) code[1 << k] = '1';
    return code;
}

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip, data; char ch; int n, e;
    cout << "Receiver IP (127.0.0.1 if same PC): ";  cin >> ip;
    cout << "Character: ";                           cin >> ch;
    cout << "7-bit or 8-bit ASCII (7/8): ";          cin >> n;
    for (int i = n - 1; i >= 0; i--) data += ((ch >> i) & 1) ? '1' : '0';
    string code = encode(data);
    cout << "Data bits    : " << data << "\nHamming code : " << code.substr(1) << "\n";
    cout << "Position to corrupt (0 = none): ";      cin >> e;
    if (e >= 1 && e < (int)code.size()) code[e] = (code[e] == '0') ? '1' : '0';

    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Connect failed\n"; return 1; }
    send(s, code.c_str() + 1, code.size() - 1, 0);
    cout << "Sent         : " << code.substr(1) << "\n";
    char buf[100];
    n = recv(s, buf, sizeof(buf) - 1, 0);
    if (n > 0) { buf[n] = 0; cout << "Receiver says: " << buf << "\n"; }
    closesocket(s);
    return 0;
}
