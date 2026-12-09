// Exp 10b and 12: TCP file SENDER (client). Works for text, audio and video.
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

int main() {
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2,2), &w);     // needed only on Windows
#endif
    string ip, path;
    cout << "Server IP (127.0.0.1 if same PC): ";  cin >> ip;
    cin.ignore();
    cout << "File to send: ";                      getline(cin, path);
    ifstream f(path.c_str(), ios::binary);
    if (!f) { cout << "File not found\n"; return 1; }

    int s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_port = htons(4545);
    a.sin_addr.s_addr = inet_addr(ip.c_str());
    if (connect(s, (sockaddr*)&a, sizeof(a)) < 0) { cout << "Connect failed\n"; return 1; }

    char name[256] = {0};                                 // send only the name, not the folder
    strncpy(name, path.substr(path.find_last_of("/\\") + 1).c_str(), 255);
    send(s, name, 256, 0);

    char buf[4096];
    long total = 0;
    while (f.read(buf, sizeof(buf)) || f.gcount() > 0) {  // last block may be smaller
        send(s, buf, f.gcount(), 0);
        total += f.gcount();
    }
    shutdown(s, 1);                                       // 1 = no more sending, still receiving
    cout << "Sent " << total << " bytes\n";
    int n = recv(s, buf, sizeof(buf) - 1, 0);
    if (n > 0) { buf[n] = 0; cout << buf << "\n"; }
    closesocket(s);
    return 0;
}
