// ============================================================================
//  Experiment 16 - DNS lookup : hostname <-> IP address
//
//  Given a hostname it returns its IPv4/IPv6 addresses; given an IP address it
//  returns the hostname (reverse / PTR lookup).  This is exactly what the
//  resolver inside nslookup does with the system DNS server.
//
//  Build (Windows/MinGW): g++ -std=c++17 -O2 exp16_dns_lookup.cpp -o exp16 -lws2_32
//  Build (Linux/macOS)  : g++ -std=c++17 -O2 exp16_dns_lookup.cpp -o exp16
//
//  Run   : exp16 google.com
//          exp16 127.0.0.1 localhost
//          exp16                       (interactive)
// ============================================================================
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <set>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <arpa/inet.h>
  #include <netdb.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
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

static string gaiMessage(int rc) {
#ifdef _WIN32
    const char* s = gai_strerrorA(rc);
#else
    const char* s = gai_strerror(rc);
#endif
    return s ? s : "unknown resolver error";
}

static bool isNumericAddress(const string& s) {
    in_addr a4{};
    in6_addr a6{};
    return inet_pton(AF_INET, s.c_str(), &a4) == 1 ||
           inet_pton(AF_INET6, s.c_str(), &a6) == 1;
}

static string numericHost(const sockaddr* sa, socklen_t len) {
    char buf[NI_MAXHOST] = {0};
    if (getnameinfo(sa, len, buf, sizeof(buf), nullptr, 0, NI_NUMERICHOST) == 0) return buf;
    return "?";
}

static void forwardLookup(const string& name) {
    cout << "\n  forward lookup (A / AAAA) for \"" << name << "\"\n";
    cout << "  --------------------------------------------------------------\n";

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_CANONNAME;

    addrinfo* res = nullptr;
    int rc = getaddrinfo(name.c_str(), nullptr, &hints, &res);
    if (rc != 0) {
        cout << "  FAILED: " << gaiMessage(rc) << "\n";
        return;
    }

    if (res->ai_canonname) cout << "  canonical name : " << res->ai_canonname << "\n";

    set<string> seen;
    int n = 0;
    for (addrinfo* p = res; p; p = p->ai_next) {
        string addr = numericHost(p->ai_addr, (socklen_t)p->ai_addrlen);
        if (!seen.insert(addr).second) continue;
        cout << "  address " << ++n << "      : " << addr
             << (p->ai_family == AF_INET ? "   (IPv4)" : "   (IPv6)") << "\n";
    }
    if (n == 0) cout << "  no addresses returned\n";
    freeaddrinfo(res);
}

static void reverseLookup(const string& ip) {
    cout << "\n  reverse lookup (PTR) for \"" << ip << "\"\n";
    cout << "  --------------------------------------------------------------\n";

    sockaddr_storage ss{};
    socklen_t len = 0;

    sockaddr_in a4{};
    sockaddr_in6 a6{};

    if (inet_pton(AF_INET, ip.c_str(), &a4.sin_addr) == 1) {
        a4.sin_family = AF_INET;
        memcpy(&ss, &a4, sizeof(a4));
        len = sizeof(a4);
    } else if (inet_pton(AF_INET6, ip.c_str(), &a6.sin6_addr) == 1) {
        a6.sin6_family = AF_INET6;
        memcpy(&ss, &a6, sizeof(a6));
        len = sizeof(a6);
    } else {
        cout << "  not a valid IP address\n";
        return;
    }

    char host[NI_MAXHOST] = {0};
    int rc = getnameinfo((sockaddr*)&ss, len, host, sizeof(host), nullptr, 0, NI_NAMEREQD);
    if (rc != 0) {
        cout << "  no PTR record: " << gaiMessage(rc) << "\n";
        cout << "  (the numeric address still works for connections)\n";
        return;
    }
    cout << "  hostname : " << host << "\n";
    cout << "  This is the name a DNS server returns for the PTR query of " << ip << ".\n";
}

static void lookup(const string& query) {
    if (isNumericAddress(query)) reverseLookup(query);
    else                         forwardLookup(query);
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 16 : DNS LOOKUP (HOSTNAME <-> IP ADDRESS)\n";
    cout << "=================================================================\n";

    if (!netInit()) { cerr << "Winsock init failed\n"; return 1; }

    if (argc > 1) {
        for (int i = 1; i < argc; ++i) lookup(argv[i]);
        return 0;
    }

    cout << "Enter a hostname (google.com) or an IP (8.8.8.8). Blank line quits.\n";
    string line;
    while (true) {
        cout << "\ndns> ";
        if (!getline(cin, line)) break;
        if (line.empty()) break;
        lookup(line);
    }
    return 0;
}
