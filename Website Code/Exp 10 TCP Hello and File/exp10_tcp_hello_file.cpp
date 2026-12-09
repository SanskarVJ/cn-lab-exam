// ============================================================================
//  Experiment 10 - TCP Berkeley sockets : "say hello" and file transfer
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp10_tcp_hello_file.cpp -o exp10 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp10_tcp_hello_file.cpp -o exp10
//
//  Run:
//    exp10 server [port] [save-dir]
//    exp10 client <host> <port> hello <your-name>
//    exp10 client <host> <port> send <file>
//
//  Two machines on the same Wi-Fi/LAN: run the server on one, put its IPv4
//  address in the client command on the other (ipconfig / ifconfig).
//  Capture with Wireshark using filter: tcp.port == 8080
// ============================================================================
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  using socket_t     = SOCKET;
  using socklen_type = int;
  constexpr socket_t BAD_SOCKET = INVALID_SOCKET;
  #define CLOSE_SOCKET closesocket
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <unistd.h>
  using socket_t     = int;
  using socklen_type = socklen_t;
  constexpr socket_t BAD_SOCKET = -1;
  #define CLOSE_SOCKET close
#endif

using namespace std;
namespace fs = std::filesystem;

static const uint16_t DEFAULT_PORT = 8080;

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

static bool recvAll(socket_t s, void* data, size_t len) {
    char* p = static_cast<char*>(data);
    while (len > 0) {
        int n = recv(s, p, (int)len, 0);
        if (n <= 0) return false;
        p += n;
        len -= (size_t)n;
    }
    return true;
}

struct FileHeader {
    char     magic[8];       // "CNLABF1"
    char     name[128];      // base name of the file
    uint64_t size;           // payload bytes
    uint64_t hash;           // FNV-1a 64 of the payload
};

struct Fnv1a {
    uint64_t h = 1469598103934665603ull;
    void add(const uint8_t* p, size_t n) {
        for (size_t i = 0; i < n; ++i) {
            h ^= p[i];
            h *= 1099511628211ull;
        }
    }
};

static string hex64(uint64_t v) {
    ostringstream os;
    os << hex << v;
    return os.str();
}

static bool sendText(socket_t s, const string& text) {
    uint32_t len = (uint32_t)text.size();
    return sendAll(s, &len, sizeof(len)) && sendAll(s, text.data(), text.size());
}

static bool recvText(socket_t s, string& text) {
    uint32_t len = 0;
    if (!recvAll(s, &len, sizeof(len)) || len > 65535) return false;
    text.assign(len, '\0');
    return len == 0 || recvAll(s, &text[0], len);
}

// --------------------------------------------------------------------------
//  Server
// --------------------------------------------------------------------------
static void handleClient(socket_t c, const string& saveDir) {
    char op = 0;
    if (!recvAll(c, &op, 1)) { CLOSE_SOCKET(c); return; }

    if (op == 'H') {
        uint16_t len = 0;
        if (!recvAll(c, &len, sizeof(len))) { CLOSE_SOCKET(c); return; }
        string name(len, '\0');
        if (len && !recvAll(c, &name[0], len)) { CLOSE_SOCKET(c); return; }
        cout << "[HELLO] client says its name is \"" << name << "\"\n";
        string reply = "Hello, " + name + "! This is the TCP server on port " +
                       to_string(DEFAULT_PORT) + ". Message received over a " +
                       "connection-oriented, reliable socket.\n";
        sendText(c, reply);
    } else if (op == 'F') {
        FileHeader h{};
        if (!recvAll(c, &h, sizeof(h))) { CLOSE_SOCKET(c); return; }
        if (memcmp(h.magic, "CNLABF1", 7) != 0) {
            sendText(c, "ERR bad header");
            CLOSE_SOCKET(c);
            return;
        }
        string safeName = fs::path(h.name).filename().string();
        if (safeName.empty() || safeName == "." || safeName == "..") safeName = "received.bin";

        cout << "[FILE ] incoming \"" << safeName << "\" (" << h.size << " bytes)\n";
        fs::create_directories(saveDir);
        fs::path outPath = fs::path(saveDir) / safeName;

        ofstream out(outPath, ios::binary);
        if (!out) {
            sendText(c, "ERR cannot create " + outPath.string());
            CLOSE_SOCKET(c);
            return;
        }

        vector<char> buffer(64 * 1024);
        uint64_t left = h.size;
        Fnv1a fnv;
        auto started = chrono::steady_clock::now();

        while (left > 0) {
            size_t chunk = (size_t)min<uint64_t>(left, buffer.size());
            if (!recvAll(c, buffer.data(), chunk)) {
                cerr << "  connection dropped while receiving\n";
                sendText(c, "ERR connection dropped");
                CLOSE_SOCKET(c);
                return;
            }
            out.write(buffer.data(), (streamsize)chunk);
            fnv.add((const uint8_t*)buffer.data(), chunk);
            left -= chunk;
            cout << "\r  received " << (h.size - left) << " / " << h.size << " bytes" << flush;
        }
        out.close();
        cout << "\n";

        double seconds = chrono::duration<double>(chrono::steady_clock::now() - started).count();
        bool hashOk = (fnv.h == h.hash);
        ostringstream reply;
        reply << (hashOk ? "OK " : "ERR hash mismatch ")
              << safeName << " " << h.size << " bytes  sha-ish=" << hex64(fnv.h)
              << "  " << (seconds > 0 ? h.size / seconds / 1e6 : 0.0) << " MB/s";
        cout << "  saved to " << outPath.string() << (hashOk ? "  [checksum OK]" : "  [CHECKSUM BAD]") << "\n";
        sendText(c, reply.str());
    } else {
        sendText(c, "ERR unknown operation");
    }
    CLOSE_SOCKET(c);
}

static int runServer(int port, const string& saveDir) {
    socket_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }

    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons((uint16_t)port);

    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) {
        cerr << "bind() failed on port " << port << " (already in use?)\n";
        CLOSE_SOCKET(srv);
        return 1;
    }
    if (listen(srv, 5) != 0) { cerr << "listen() failed\n"; CLOSE_SOCKET(srv); return 1; }

    cout << "TCP hello/file server listening on 0.0.0.0:" << port
         << "  (save dir: " << saveDir << ")\n";
    cout << "Press Ctrl+C to stop.\n";

    while (true) {
        sockaddr_in peer{};
        socklen_type plen = sizeof(peer);
        socket_t c = accept(srv, (sockaddr*)&peer, &plen);
        if (c == BAD_SOCKET) { cerr << "accept() failed\n"; break; }

        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        cout << "\n--- connection from " << ip << ":" << ntohs(peer.sin_port) << " ---\n";
        handleClient(c, saveDir);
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
    addr.sin_port   = htons((uint16_t)port);
    if (inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
        // allow hostnames such as localhost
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
        cerr << "connect() failed - is the server running on " << host << ":" << port << "?\n";
        CLOSE_SOCKET(s);
        return BAD_SOCKET;
    }
    return s;
}

static int clientHello(const string& host, int port, const string& name) {
    socket_t s = connectTo(host, port);
    if (s == BAD_SOCKET) return 1;

    char op = 'H';
    uint16_t len = (uint16_t)name.size();
    sendAll(s, &op, 1);
    sendAll(s, &len, sizeof(len));
    sendAll(s, name.data(), name.size());

    string reply;
    if (recvText(s, reply)) cout << "server> " << reply << "\n";
    else                  cout << "no reply from server\n";
    CLOSE_SOCKET(s);
    return 0;
}

static int clientSendFile(const string& host, int port, const string& path) {
    ifstream in(path, ios::binary | ios::ate);
    if (!in) { cerr << "cannot open " << path << "\n"; return 1; }
    uint64_t size = (uint64_t)in.tellg();
    in.seekg(0);

    vector<char> data((size_t)size);
    if (size && !in.read(data.data(), (streamsize)size)) { cerr << "read failed\n"; return 1; }

    Fnv1a fnv;
    fnv.add((const uint8_t*)data.data(), data.size());

    socket_t s = connectTo(host, port);
    if (s == BAD_SOCKET) return 1;

    FileHeader h{};
    memcpy(h.magic, "CNLABF1", 7);
    string base = fs::path(path).filename().string();
    strncpy(h.name, base.c_str(), sizeof(h.name) - 1);
    h.size = size;
    h.hash = fnv.h;

    char op = 'F';
    sendAll(s, &op, 1);
    sendAll(s, &h, sizeof(h));

    auto started = chrono::steady_clock::now();
    const size_t CHUNK = 64 * 1024;
    for (size_t off = 0; off < data.size(); off += CHUNK) {
        size_t n = min(CHUNK, data.size() - off);
        if (!sendAll(s, data.data() + off, n)) { cerr << "send failed\n"; CLOSE_SOCKET(s); return 1; }
        cout << "\r  sent " << min<uint64_t>(size, off + n) << " / " << size << " bytes" << flush;
    }
    cout << "\n";

    string reply;
    if (recvText(s, reply)) cout << "server> " << reply << "\n";
    CLOSE_SOCKET(s);

    double seconds = chrono::duration<double>(chrono::steady_clock::now() - started).count();
    cout << "  local file : " << base << " (" << size << " bytes)\n";
    cout << "  checksum   : " << hex64(fnv.h) << "\n";
    cout << "  transmit   : " << (seconds > 0 ? size / seconds / 1e6 : 0.0) << " MB/s\n";
    return 0;
}

static void usage() {
    cout << "Usage:\n"
            "  exp10 server [port] [save-dir]\n"
            "  exp10 client <host> <port> hello <name>\n"
            "  exp10 client <host> <port> send <file>\n\n"
            "Example (same machine):\n"
            "  exp10 server 8080 received\n"
            "  exp10 client 127.0.0.1 8080 hello Siddesh\n"
            "  exp10 client 127.0.0.1 8080 send video.mp4\n";
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 10 : TCP SOCKETS - HELLO AND FILE TRANSFER\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock initialisation failed\n"; return 1; }
    if (argc < 2) { usage(); return 1; }

    string mode = argv[1];

    if (mode == "server") {
        int port = (argc > 2) ? atoi(argv[2]) : DEFAULT_PORT;
        string dir = (argc > 3) ? argv[3] : "received";
        return runServer(port, dir);
    }

    if (mode == "client") {
        if (argc < 5) { usage(); return 1; }
        string host = argv[2];
        int port    = atoi(argv[3]);
        string what = argv[4];
        if (what == "hello") {
            string name = (argc > 5) ? argv[5] : "client";
            return clientHello(host, port, name);
        }
        if (what == "send") {
            if (argc < 6) { usage(); return 1; }
            return clientSendFile(host, port, argv[5]);
        }
        usage();
        return 1;
    }

    usage();
    return 1;
}
