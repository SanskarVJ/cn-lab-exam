// ============================================================================
//  Experiment 13 - UDP socket file transfer (script / text / audio / video)
//
//  UDP is connectionless and unreliable, so this program implements its own
//  stop-and-wait reliability layer on top of it:
//     * a metadata packet (name, size, checksum)
//     * numbered 1024-byte DATA packets
//     * one ACK per packet, with a 700 ms timeout and up to 10 retries
//  Duplicate packets are detected by sequence number and re-acknowledged.
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp13_udp_file_transfer.cpp -o exp13 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp13_udp_file_transfer.cpp -o exp13
//
//  Run:
//    exp13 server [port] [save-dir]
//    exp13 client <host> <port> <file>
//
//  Wireshark filter: udp.port == 6060
// ============================================================================
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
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
namespace fs = std::filesystem;

static const uint16_t DEFAULT_PORT = 6060;
static const size_t   MAX_PAYLOAD  = 1024;

#pragma pack(push, 1)
struct MetaPacket {
    char     magic[8];      // "CNLABU1"
    char     name[128];
    uint64_t size;
    uint64_t hash;
};
struct DataPacket {
    char     magic[4];      // "DTA1"
    uint32_t seq;
    uint16_t len;
};
struct AckPacket {
    char     magic[4];      // "ACK1"
    uint32_t seq;
};
#pragma pack(pop)

struct Fnv1a {
    uint64_t h = 1469598103934665603ull;
    void add(const uint8_t* p, size_t n) {
        for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    }
};

static string hex64(uint64_t v) { ostringstream os; os << hex << v; return os.str(); }

static bool netInit() {
#ifdef _WIN32
    WSADATA w;
    return WSAStartup(MAKEWORD(2, 2), &w) == 0;
#else
    return true;
#endif
}

static void setRecvTimeout(socket_t s, int milliseconds) {
#ifdef _WIN32
    DWORD t = (DWORD)milliseconds;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&t, sizeof(t));
#else
    timeval tv{};
    tv.tv_sec  = milliseconds / 1000;
    tv.tv_usec = (milliseconds % 1000) * 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

static int runServer(int port, const string& saveDir) {
    socket_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);

    if (bind(s, (sockaddr*)&addr, sizeof(addr)) != 0) { cerr << "bind() failed on port " << port << "\n"; return 1; }

    cout << "UDP file server on 0.0.0.0:" << port << "  (saving to " << saveDir << ")\n";
    fs::create_directories(saveDir);

    ofstream out;
    fs::path outPath;
    string fileName;
    uint64_t expectedSize = 0, written = 0;
    uint64_t expectedHash = 0;
    uint32_t expectedSeq = 0;
    Fnv1a fnv;
    bool receiving = false;
    auto lastActivity = chrono::steady_clock::now();

    vector<char> buffer(65536);

    while (true) {
        sockaddr_in peer{};
        socklen_type plen = sizeof(peer);
        int n = recvfrom(s, buffer.data(), (int)buffer.size(), 0, (sockaddr*)&peer, &plen);
        if (n <= 0) continue;

        if (n >= (int)sizeof(MetaPacket) && memcmp(buffer.data(), "CNLABU1", 7) == 0) {
            MetaPacket meta{};
            memcpy(&meta, buffer.data(), sizeof(meta));

            if (receiving) { out.close(); cout << "\n  previous transfer aborted\n"; }

            fileName = fs::path(meta.name).filename().string();
            if (fileName.empty()) fileName = "received.bin";
            outPath = fs::path(saveDir) / fileName;
            expectedSize = meta.size;
            expectedHash = meta.hash;
            written = 0;
            expectedSeq = 0;
            fnv = Fnv1a{};
            receiving = true;

            out.close();
            out.open(outPath, ios::binary);
            if (!out) {
                cerr << "cannot create " << outPath.string() << "\n";
                receiving = false;
                continue;
            }

            AckPacket ack{};
            memcpy(ack.magic, "ACK1", 4);
            ack.seq = 0xFFFFFFFFu;   // "metadata accepted"
            sendto(s, (const char*)&ack, sizeof(ack), 0, (sockaddr*)&peer, plen);

            cout << "\n[META] file \"" << fileName << "\"  " << expectedSize << " bytes\n";
            lastActivity = chrono::steady_clock::now();
            continue;
        }

        if (!receiving) continue;

        if (n >= (int)sizeof(DataPacket) && memcmp(buffer.data(), "DTA1", 3) == 0) {
            DataPacket dp{};
            memcpy(&dp, buffer.data(), sizeof(dp));
            size_t payload = n - sizeof(DataPacket);
            if (dp.len < payload) payload = dp.len;

            if (dp.seq == expectedSeq) {
                out.write(buffer.data() + sizeof(DataPacket), (streamsize)payload);
                fnv.add((const uint8_t*)buffer.data() + sizeof(DataPacket), payload);
                written += payload;
                ++expectedSeq;
                lastActivity = chrono::steady_clock::now();
                cout << "\r  received " << written << " / " << expectedSize << " bytes" << flush;
            }
            // Duplicate or out-of-order: just repeat the last good ACK.
            AckPacket ack{};
            memcpy(ack.magic, "ACK1", 4);
            ack.seq = expectedSeq - 1;
            sendto(s, (const char*)&ack, sizeof(ack), 0, (sockaddr*)&peer, plen);

            if (written >= expectedSize) {
                out.close();
                bool ok = (written == expectedSize && fnv.h == expectedHash);
                cout << "\n  transfer complete: " << written << " bytes, checksum "
                     << (ok ? "OK" : "MISMATCH") << "  -> " << outPath.string() << "\n";
                receiving = false;
            }
        }
    }
    return 0;
}

static int runClient(const string& host, int port, const string& path) {
    ifstream in(path, ios::binary | ios::ate);
    if (!in) { cerr << "cannot open " << path << "\n"; return 1; }
    uint64_t size = (uint64_t)in.tellg();
    in.seekg(0);
    vector<char> data((size_t)size);
    if (size && !in.read(data.data(), (streamsize)size)) { cerr << "read failed\n"; return 1; }

    Fnv1a fnv;
    fnv.add((const uint8_t*)data.data(), data.size());

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host.c_str(), &server.sin_addr) != 1) {
        addrinfo hints{}, *res = nullptr;
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;
        if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) {
            cerr << "cannot resolve " << host << "\n";
            return 1;
        }
        server.sin_addr = ((sockaddr_in*)res->ai_addr)->sin_addr;
        freeaddrinfo(res);
    }

    socket_t s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s == BAD_SOCKET) return 1;
    setRecvTimeout(s, 700);

    auto sendAndWaitAck = [&](const char* pkt, size_t len, uint32_t wantSeq, int tries) -> bool {
        for (int attempt = 1; attempt <= tries; ++attempt) {
            sendto(s, pkt, (int)len, 0, (sockaddr*)&server, sizeof(server));
            char reply[64];
            sockaddr_in from{};
            socklen_type flen = sizeof(from);
            int n = recvfrom(s, reply, sizeof(reply), 0, (sockaddr*)&from, &flen);
            if (n >= (int)sizeof(AckPacket) && memcmp(reply, "ACK1", 4) == 0) {
                AckPacket a{};
                memcpy(&a, reply, sizeof(a));
                if (a.seq == wantSeq) return true;
            }
            cout << "\r  retry (timeout) ..." << flush;
        }
        return false;
    };

    MetaPacket meta{};
    memcpy(meta.magic, "CNLABU1", 7);
    string base = fs::path(path).filename().string();
    strncpy(meta.name, base.c_str(), sizeof(meta.name) - 1);
    meta.size = size;
    meta.hash = fnv.h;

    cout << "  file     : " << base << "\n  size     : " << size << " bytes\n"
         << "  checksum : " << hex64(fnv.h) << "\n";

    if (!sendAndWaitAck((const char*)&meta, sizeof(meta), 0xFFFFFFFFu, 5)) {
        cerr << "\nserver did not acknowledge the metadata packet\n";
        CLOSE_SOCKET(s);
        return 1;
    }

    auto t0 = chrono::steady_clock::now();
    uint32_t seq = 0;
    int retransmits = 0;
    const size_t CHUNK = MAX_PAYLOAD;

    for (size_t off = 0; off < data.size(); off += CHUNK) {
        size_t n = min(CHUNK, data.size() - off);
        vector<char> pkt(sizeof(DataPacket) + n);
        DataPacket* dp = (DataPacket*)pkt.data();
        memcpy(dp->magic, "DTA1", 4);
        dp->seq = seq;
        dp->len = (uint16_t)n;
        memcpy(pkt.data() + sizeof(DataPacket), data.data() + off, n);

        bool acked = false;
        for (int attempt = 1; attempt <= 10 && !acked; ++attempt) {
            sendto(s, pkt.data(), (int)pkt.size(), 0, (sockaddr*)&server, sizeof(server));
            char reply[64];
            sockaddr_in from{};
            socklen_type flen = sizeof(from);
            int rn = recvfrom(s, reply, sizeof(reply), 0, (sockaddr*)&from, &flen);
            if (rn >= (int)sizeof(AckPacket) && memcmp(reply, "ACK1", 4) == 0) {
                AckPacket a{};
                memcpy(&a, reply, sizeof(a));
                if (a.seq == seq) acked = true;
            }
            if (!acked) { ++retransmits; cout << "\r  seq " << seq << " timeout, resending" << flush; }
        }
        if (!acked) { cerr << "\npacket " << seq << " never acknowledged, aborting\n"; CLOSE_SOCKET(s); return 1; }

        ++seq;
        cout << "\r  sent " << min<uint64_t>(size, off + n) << " / " << size
             << " bytes  (packet " << seq << ")" << flush;
    }
    cout << "\n";

    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "  packets  : " << seq << ", retransmissions: " << retransmits << "\n";
    cout << "  time     : " << fixed << setprecision(2) << sec << " s  ("
         << (sec > 0 ? size / sec / 1e3 : 0.0) << " kB/s)\n";
    cout << "  note: UDP gives no delivery guarantee - the ACK/retry layer above\n"
            "        is what makes the file arrive intact.\n";
    CLOSE_SOCKET(s);
    return 0;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 13 : UDP FILE TRANSFER (TEXT / SCRIPT / AUDIO / VIDEO)\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }
    if (argc < 2) {
        cout << "Usage:\n  exp13 server [port] [save-dir]\n"
                "  exp13 client <host> <port> <file>\n";
        return 1;
    }

    string mode = argv[1];
    if (mode == "server")
        return runServer(argc > 2 ? atoi(argv[2]) : DEFAULT_PORT,
                         argc > 3 ? argv[3] : "received_udp");

    if (mode == "client") {
        if (argc < 5) { cerr << "client needs <host> <port> <file>\n"; return 1; }
        return runClient(argv[2], atoi(argv[3]), argv[4]);
    }
    cerr << "unknown mode\n";
    return 1;
}
