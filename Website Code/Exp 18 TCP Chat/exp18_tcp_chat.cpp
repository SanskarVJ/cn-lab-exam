// ============================================================================
//  Experiment 18 - Multithreaded TCP chat (peer to peer / LAN)
//
//  The server is a rendezvous point: every client gets its own thread, and
//  every message is broadcast to all the other clients.  That is the standard
//  multithreaded server pattern (one thread per connection).
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp18_tcp_chat.cpp -o exp18 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp18_tcp_chat.cpp -o exp18 -pthread
//
//  Run:
//    exp18 server [port]                       (default 5050)
//    exp18 client <host> <port> <nickname>
//
//  Type /quit to leave.  Wireshark filter: tcp.port == 5050
// ============================================================================
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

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
  #include <unistd.h>
  using socket_t = int;
  using socklen_type = socklen_t;
  constexpr socket_t BAD_SOCKET = -1;
  #define CLOSE_SOCKET close
#endif

using namespace std;

static const uint16_t DEFAULT_PORT = 5050;

static bool netInit() {
#ifdef _WIN32
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
#else
    return true;
#endif
}

static bool sendAll(socket_t s, const void* data, size_t len) {
    const char* p = static_cast<const char*>(data);
    while (len > 0) {
        int n = send(s, p, (int)len, 0);
        if (n <= 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

// Serialised so two threads never interleave bytes on the same socket.
static bool sendLine(socket_t s, const string& line) {
    static mutex sendMutex;
    lock_guard<mutex> lock(sendMutex);
    return sendAll(s, line.data(), line.size());
}

static bool recvLine(socket_t s, string& line) {
    line.clear();
    char c;
    while (true) {
        int n = recv(s, &c, 1, 0);
        if (n <= 0) return false;
        if (c == '\n') return true;
        if (c != '\r') line.push_back(c);
    }
}

// --------------------------------------------------------------------------
//  Server
// --------------------------------------------------------------------------
struct Peer {
    socket_t sock;
    string   name;
};

static vector<Peer> g_peers;
static mutex       g_peersMutex;

static void broadcast(const string& message, socket_t except) {
    lock_guard<mutex> lock(g_peersMutex);
    for (const Peer& p : g_peers) {
        if (p.sock == except) continue;
        sendLine(p.sock, message);
    }
}

static void clientThread(socket_t sock) {
    string first;
    if (!recvLine(sock, first)) { CLOSE_SOCKET(sock); return; }

    string name = first;
    if (name.rfind("NAME ", 0) == 0) name = name.substr(5);
    if (name.empty()) name = "guest";

    {
        lock_guard<mutex> lock(g_peersMutex);
        g_peers.push_back({sock, name});
    }
    cout << "[+] " << name << " connected\n";
    sendLine(sock, "* welcome, " + name + "! You are in the lab chat. Type /quit to leave.\n");
    broadcast("* " + name + " joined the chat\n", sock);

    string line;
    while (recvLine(sock, line)) {
        if (line == "/quit") break;
        if (line.empty()) continue;
        cout << "[" << name << "] " << line << "\n";
        broadcast(name + ": " + line + "\n", sock);
    }

    {
        lock_guard<mutex> lock(g_peersMutex);
        for (size_t i = 0; i < g_peers.size(); ++i) {
            if (g_peers[i].sock == sock) { g_peers.erase(g_peers.begin() + i); break; }
        }
    }
    broadcast("* " + name + " left the chat\n", sock);
    cout << "[-] " << name << " disconnected\n";
    CLOSE_SOCKET(sock);
}

static int runServer(int port) {
    socket_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { cerr << "bind() failed\n"; return 1; }
    if (listen(srv, 8) != 0) { cerr << "listen() failed\n"; return 1; }

    cout << "Multithreaded TCP chat server on 0.0.0.0:" << port
         << "\n(one thread per client, Ctrl+C to stop)\n";

    while (true) {
        sockaddr_in peer{};
        socklen_type plen = sizeof(peer);
        socket_t c = accept(srv, (sockaddr*)&peer, &plen);
        if (c == BAD_SOCKET) break;
        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        cout << "[*] connection from " << ip << ":" << ntohs(peer.sin_port) << "\n";
        thread(clientThread, c).detach();
    }
    CLOSE_SOCKET(srv);
    return 0;
}

// --------------------------------------------------------------------------
//  Client
// --------------------------------------------------------------------------
static socket_t connectTo(const string& host, int port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) {
            cerr << "cannot resolve " << host << "\n";
            return BAD_SOCKET;
        }
        addr.sin_addr = ((sockaddr_in*)res->ai_addr)->sin_addr;
        freeaddrinfo(res);
    }
    socket_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == BAD_SOCKET) return BAD_SOCKET;
    if (connect(s, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cerr << "connect() failed - start the server first\n";
        CLOSE_SOCKET(s);
        return BAD_SOCKET;
    }
    return s;
}

static int runClient(const string& host, int port, const string& name) {
    socket_t s = connectTo(host, port);
    if (s == BAD_SOCKET) return 1;

    sendLine(s, "NAME " + name + "\n");

    atomic<bool> running{true};
    thread reader([&]() {
        string line;
        while (running && recvLine(s, line))
            cout << "\r" << line << "\n> " << flush;
    });

    cout << "Connected as " << name << ". Type messages, /quit to leave.\n> " << flush;
    string line;
    while (getline(cin, line)) {
        if (line == "/quit") { sendLine(s, "/quit\n"); break; }
        if (line.empty()) { cout << "> " << flush; continue; }
        sendLine(s, line + "\n");
        cout << "> " << flush;
    }

    running = false;
    CLOSE_SOCKET(s);
#ifdef _WIN32
    Sleep(100);
#else
    usleep(100000);
#endif
    if (reader.joinable()) reader.detach();
    return 0;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 18 : MULTITHREADED TCP CHAT\n";
    cout << "=================================================================\n";
    cout.setf(ios::unitbuf);   // keep the server log usable when redirected

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }
    if (argc < 2) {
        cout << "Usage:\n  exp18 server [port]\n  exp18 client <host> <port> <nickname>\n";
        return 1;
    }

    if (string(argv[1]) == "server") return runServer(argc > 2 ? atoi(argv[2]) : DEFAULT_PORT);

    if (string(argv[1]) == "client") {
        if (argc < 5) { cerr << "client needs <host> <port> <nickname>\n"; return 1; }
        return runClient(argv[2], atoi(argv[3]), argv[4]);
    }

    cerr << "unknown mode\n";
    return 1;
}
