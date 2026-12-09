// ============================================================================
//  Experiment 19 - Multithreaded UDP chat
//
//  Two (or more) peers bind a UDP port each.  A receiver thread prints every
//  datagram, while the main thread reads the keyboard and sends datagrams to
//  the peer.  No connection is established: each message is an independent
//  datagram, exactly what the UDP header describes.
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp19_udp_chat.cpp -o exp19 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp19_udp_chat.cpp -o exp19 -pthread
//
//  Run:
//    exp19 <local-port> <peer-host> <peer-port> <nickname>
//    Peer A: exp19 9301 127.0.0.1 9302 A
//    Peer B: exp19 9302 127.0.0.1 9301 B
//
//  Type /quit to leave.  Wireshark filter: udp.port == 9301 or udp.port == 9302
// ============================================================================
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socket_t = SOCKET;
  using socklen_type = int;
  constexpr socket_t BAD_SOCKET = INVALID_SOCKET;
  #define CLOSE_SOCKET closesocket
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <unistd.h>
  using socket_t = int;
  using socklen_type = socklen_t;
  constexpr socket_t BAD_SOCKET = -1;
  #define CLOSE_SOCKET close
#endif

using namespace std;

static bool netInit() {
#ifdef _WIN32
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
#else
    return true;
#endif
}

static void setTimeout(socket_t s, int milliseconds) {
#ifdef _WIN32
    DWORD t = (DWORD)milliseconds;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof(t));
#else
    timeval tv{};
    tv.tv_sec = milliseconds / 1000;
    tv.tv_usec = (milliseconds % 1000) * 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

static bool resolve(const string& host, uint16_t port, sockaddr_in& out) {
    out = sockaddr_in{};
    out.sin_family = AF_INET;
    out.sin_port = htons(port);
    if (inet_pton(AF_INET, host.c_str(), &out.sin_addr) == 1) return true;

    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) return false;
    out.sin_addr = ((sockaddr_in*)res->ai_addr)->sin_addr;
    freeaddrinfo(res);
    return true;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 19 : MULTITHREADED UDP CHAT\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }
    if (argc < 5) {
        cout << "Usage: exp19 <local-port> <peer-host> <peer-port> <nickname>\n"
                "Peer A: exp19 9301 127.0.0.1 9302 A\n"
                "Peer B: exp19 9302 127.0.0.1 9301 B\n";
        return 1;
    }

    int localPort = atoi(argv[1]);
    string peerHost = argv[2];
    int peerPort = atoi(argv[3]);
    string name = argv[4];

    socket_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons((uint16_t)localPort);
    if (bind(s, (sockaddr*)&local, sizeof(local)) != 0) {
        cerr << "bind() failed on UDP port " << localPort << "\n";
        return 1;
    }
    setTimeout(s, 200);

    sockaddr_in peer{};
    if (!resolve(peerHost, (uint16_t)peerPort, peer)) {
        cerr << "cannot resolve " << peerHost << "\n";
        return 1;
    }

    cout << "  " << name << " listening on UDP " << localPort
         << ", peer " << peerHost << ":" << peerPort << "\n"
         << "  Type messages, /quit to leave.\n\n";

    atomic<bool> running{true};

    thread receiver([&]() {
        char buffer[2048];
        while (running) {
            sockaddr_in from{};
            socklen_type flen = sizeof(from);
            int n = recvfrom(s, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&from, &flen);
            if (n <= 0) continue;
            buffer[n] = 0;

            char ip[INET_ADDRSTRLEN] = "?";
            inet_ntop(AF_INET, &from.sin_addr, ip, sizeof(ip));
            cout << "\r[" << ip << ":" << ntohs(from.sin_port) << "] " << buffer << "\n> " << flush;
        }
    });

    string line;
    cout << "> " << flush;
    while (getline(cin, line)) {
        if (line == "/quit") {
            string bye = name + " left the chat";
            sendto(s, bye.c_str(), (int)bye.size(), 0, (sockaddr*)&peer, sizeof(peer));
            break;
        }
        if (line.empty()) { cout << "> " << flush; continue; }

        string message = name + ": " + line;
        int sent = sendto(s, message.c_str(), (int)message.size(), 0,
                          (sockaddr*)&peer, sizeof(peer));
        if (sent < 0) cerr << "\n  sendto() failed\n";
        cout << "> " << flush;
    }

    running = false;
    if (receiver.joinable()) receiver.join();
    CLOSE_SOCKET(s);
    cout << "\nbye\n";
    return 0;
}
