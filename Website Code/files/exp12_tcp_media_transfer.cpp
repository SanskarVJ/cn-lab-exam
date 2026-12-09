// ============================================================================
//  Experiment 12 - TCP audio / video file transfer
//
//  Same reliable byte-stream idea as Experiment 10, but the header carries a
//  media type and the tools report codec/extension, transfer time and
//  throughput.  Works for .mp3 .wav .m4a .aac .ogg .flac (audio) and
//  .mp4 .mkv .avi .mov .webm (video), and for any other file as a fallback.
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp12_tcp_media_transfer.cpp -o exp12 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp12_tcp_media_transfer.cpp -o exp12
//
//  Run:
//    exp12 server [port] [save-dir]
//    exp12 client <host> <port> <audio-or-video-file>
//
//  Wireshark filter: tcp.port == 7070    (Follow > TCP Stream to see the bytes)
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
  #include <unistd.h>
  using socket_t = int;
  using socklen_type = socklen_t;
  constexpr socket_t BAD_SOCKET = -1;
  #define CLOSE_SOCKET close
#endif

using namespace std;
namespace fs = std::filesystem;

static const uint16_t DEFAULT_PORT = 7070;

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

struct MediaHeader {
    char     magic[8];       // "CNM12\0\0\0"
    char     name[128];
    char     kind[8];        // "AUDIO", "VIDEO", "FILE"
    uint64_t size;
    uint64_t hash;
};

struct Fnv1a {
    uint64_t h = 1469598103934665603ull;
    void add(const uint8_t* p, size_t n) {
        for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
    }
};

static string hex64(uint64_t v) { ostringstream os; os << hex << v; return os.str(); }

static string lower(string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

static string classify(const string& path) {
    string ext = lower(fs::path(path).extension().string());
    static const vector<string> audio = {".mp3", ".wav", ".m4a", ".aac", ".ogg", ".flac", ".wma"};
    static const vector<string> video = {".mp4", ".mkv", ".avi", ".mov", ".webm", ".wmv", ".flv"};
    if (find(audio.begin(), audio.end(), ext) != audio.end()) return "AUDIO";
    if (find(video.begin(), video.end(), ext) != video.end()) return "VIDEO";
    return "FILE";
}

static string mimeOf(const string& path) {
    string ext = lower(fs::path(path).extension().string());
    if (ext == ".mp3") return "audio/mpeg";
    if (ext == ".wav") return "audio/wav";
    if (ext == ".m4a" || ext == ".aac") return "audio/aac";
    if (ext == ".ogg") return "audio/ogg";
    if (ext == ".flac") return "audio/flac";
    if (ext == ".mp4") return "video/mp4";
    if (ext == ".mkv") return "video/x-matroska";
    if (ext == ".avi") return "video/x-msvideo";
    if (ext == ".mov") return "video/quicktime";
    if (ext == ".webm") return "video/webm";
    return "application/octet-stream";
}

static bool sendText(socket_t s, const string& t) {
    uint32_t n = (uint32_t)t.size();
    return sendAll(s, &n, sizeof(n)) && sendAll(s, t.data(), t.size());
}

static bool recvText(socket_t s, string& t) {
    uint32_t n = 0;
    if (!recvAll(s, &n, sizeof(n)) || n > 65535) return false;
    t.assign(n, '\0');
    return n == 0 || recvAll(s, &t[0], n);
}

static void handleClient(socket_t c, const string& saveDir) {
    MediaHeader h{};
    if (!recvAll(c, &h, sizeof(h))) { CLOSE_SOCKET(c); return; }
    if (memcmp(h.magic, "CNM12", 5) != 0) { sendText(c, "ERR bad header"); CLOSE_SOCKET(c); return; }

    string name = fs::path(h.name).filename().string();
    if (name.empty()) name = "received.bin";
    fs::create_directories(saveDir);
    fs::path outPath = fs::path(saveDir) / name;

    cout << "\n[MEDIA] " << h.kind << " \"" << name << "\"  " << h.size << " bytes\n";

    ofstream out(outPath, ios::binary);
    if (!out) {
        sendText(c, "ERR cannot create " + outPath.string());
        CLOSE_SOCKET(c);
        return;
    }

    vector<char> buf(64 * 1024);
    uint64_t left = h.size;
    Fnv1a fnv;
    auto t0 = chrono::steady_clock::now();
    int lastPct = -1;

    while (left > 0) {
        size_t chunk = (size_t)min<uint64_t>(left, buf.size());
        if (!recvAll(c, buf.data(), chunk)) {
            sendText(c, "ERR interrupted");
            CLOSE_SOCKET(c);
            return;
        }
        out.write(buf.data(), (streamsize)chunk);
        fnv.add((const uint8_t*)buf.data(), chunk);
        left -= chunk;

        int pct = (int)((h.size - left) * 100 / (h.size ? h.size : 1));
        if (pct / 10 != lastPct / 10) { cout << "\r  " << pct << "%" << flush; lastPct = pct; }
    }
    out.close();
    cout << "\r  100%\n";

    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    bool ok = (fnv.h == h.hash);
    ostringstream reply;
    reply << (ok ? "OK" : "ERR hash") << " " << name << " " << h.size
          << " bytes " << (sec > 0 ? h.size / sec / 1e6 : 0.0) << " MB/s";
    cout << "  saved to " << outPath.string()
         << (ok ? "  [checksum OK]" : "  [CHECKSUM MISMATCH]") << "\n";
    sendText(c, reply.str());
    CLOSE_SOCKET(c);
}

static int runServer(int port, const string& dir) {
    socket_t srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == BAD_SOCKET) { cerr << "socket() failed\n"; return 1; }
    int one = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&one, sizeof(one));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (sockaddr*)&addr, sizeof(addr)) != 0) { cerr << "bind() failed\n"; return 1; }
    if (listen(srv, 5) != 0) { cerr << "listen() failed\n"; return 1; }

    cout << "TCP media server on 0.0.0.0:" << port << "  (saving to " << dir << ")\n";
    while (true) {
        sockaddr_in peer{};
        socklen_type plen = sizeof(peer);
        socket_t c = accept(srv, (sockaddr*)&peer, &plen);
        if (c == BAD_SOCKET) break;
        char ip[INET_ADDRSTRLEN] = "?";
        inet_ntop(AF_INET, &peer.sin_addr, ip, sizeof(ip));
        cout << "--- connection from " << ip << ":" << ntohs(peer.sin_port) << " ---\n";
        handleClient(c, dir);
    }
    CLOSE_SOCKET(srv);
    return 0;
}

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
        cerr << "connect() failed - is the server running?\n";
        CLOSE_SOCKET(s);
        return BAD_SOCKET;
    }
    return s;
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

    socket_t s = connectTo(host, port);
    if (s == BAD_SOCKET) return 1;

    MediaHeader h{};
    memcpy(h.magic, "CNM12", 6);
    string base = fs::path(path).filename().string();
    strncpy(h.name, base.c_str(), sizeof(h.name) - 1);
    string kind = classify(path);
    strncpy(h.kind, kind.c_str(), sizeof(h.kind) - 1);
    h.size = size;
    h.hash = fnv.h;

    if (!sendAll(s, &h, sizeof(h))) { cerr << "send header failed\n"; CLOSE_SOCKET(s); return 1; }

    cout << "  file      : " << base << "\n"
         << "  type      : " << kind << "  (" << mimeOf(path) << ")\n"
         << "  size      : " << size << " bytes\n"
         << "  checksum  : " << hex64(fnv.h) << "\n";

    auto t0 = chrono::steady_clock::now();
    const size_t CHUNK = 64 * 1024;
    int lastPct = -1;
    for (size_t off = 0; off < data.size(); off += CHUNK) {
        size_t n = min(CHUNK, data.size() - off);
        if (!sendAll(s, data.data() + off, n)) { cerr << "send failed\n"; CLOSE_SOCKET(s); return 1; }
        int pct = (int)((off + n) * 100 / (data.size() ? data.size() : 1));
        if (pct / 10 != lastPct / 10) { cout << "\r  " << pct << "%" << flush; lastPct = pct; }
    }
    cout << "\r  100%\n";

    string reply;
    if (recvText(s, reply)) cout << "server> " << reply << "\n";
    CLOSE_SOCKET(s);

    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
    cout << "  transfer  : " << fixed << setprecision(2) << sec << " s, "
         << (sec > 0 ? size / sec / 1e6 : 0.0) << " MB/s\n";
    return 0;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 12 : TCP AUDIO / VIDEO FILE TRANSFER\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }
    if (argc < 2) {
        cout << "Usage:\n  exp12 server [port] [save-dir]\n"
                "  exp12 client <host> <port> <media-file>\n";
        return 1;
    }

    if (string(argv[1]) == "server")
        return runServer(argc > 2 ? atoi(argv[2]) : DEFAULT_PORT,
                         argc > 3 ? argv[3] : "received_media");

    if (string(argv[1]) == "client") {
        if (argc < 5) { cerr << "client needs <host> <port> <file>\n"; return 1; }
        return runClient(argv[2], atoi(argv[3]), argv[4]);
    }

    cerr << "unknown mode\n";
    return 1;
}
