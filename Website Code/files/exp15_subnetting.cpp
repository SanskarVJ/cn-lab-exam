// ============================================================================
//  Experiment 15 - Subnetting and IP addressing schemes
//
//  Given an address/prefix (CIDR) the program prints the network address,
//  broadcast address, subnet mask, wildcard mask, usable host range, host
//  count, address class and whether the address is private.  It can also
//  split the network into equal subnets, which is the arithmetic behind the
//  Cisco Packet Tracer subnetting lab.
//
//  Build : g++ -std=c++17 -O2 exp15_subnetting.cpp -o exp15
//  Run   : exp15 192.168.10.25/26
//          exp15 172.16.0.0/16 --split 4
//          exp15                        (interactive)
// ============================================================================
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

static bool parseIPv4(const string& s, uint32_t& out) {
    unsigned a, b, c, d;
    char extra = 0;
    if (sscanf(s.c_str(), "%u.%u.%u.%u%c", &a, &b, &c, &d, &extra) != 4) return false;
    if (a > 255 || b > 255 || c > 255 || d > 255) return false;
    out = (a << 24) | (b << 16) | (c << 8) | d;
    return true;
}

static string ipToString(uint32_t ip) {
    ostringstream os;
    os << ((ip >> 24) & 0xFF) << '.' << ((ip >> 16) & 0xFF) << '.'
       << ((ip >> 8) & 0xFF) << '.' << (ip & 0xFF);
    return os.str();
}

static string binaryDotted(uint32_t ip) {
    ostringstream os;
    for (int shift = 24; shift >= 0; shift -= 8) {
        for (int bit = 7; bit >= 0; --bit) os << ((ip >> (shift + bit)) & 1);
        if (shift) os << '.';
    }
    return os.str();
}

static string addressClass(uint32_t ip) {
    unsigned first = ip >> 24;
    if (first == 0)   return "reserved (0.x.x.x)";
    if (first < 128)  return "A";
    if (first < 192)  return "B";
    if (first < 224)  return "C";
    if (first < 240)  return "D (multicast)";
    return "E (reserved)";
}

static bool isPrivate(uint32_t ip) {
    return ((ip >> 24) == 10) ||
           ((ip >> 20) == 0xAC1) ||                 // 172.16.0.0/12
           ((ip >> 16) == 0xC0A8) ||                // 192.168.0.0/16
           ((ip >> 24) == 127);                     // loopback
}

static uint32_t prefixMask(int prefix) {
    if (prefix == 0) return 0;
    return 0xFFFFFFFFu << (32 - prefix);
}

static void printNetwork(uint32_t ip, int prefix, const string& label = "SUBNET") {
    uint32_t mask = prefixMask(prefix);
    uint32_t network = ip & mask;
    uint32_t broadcast = network | ~mask;
    uint64_t addresses = (prefix >= 32) ? 1ull : (1ull << (32 - prefix));
    uint64_t hosts = (prefix >= 31) ? (addresses == 1 ? 1 : 2) : addresses - 2;

    cout << "\n  " << label << "\n";
    cout << "  --------------------------------------------------------------\n";
    cout << "  address        : " << ipToString(ip) << "/" << prefix << "\n";
    cout << "  address (bin)  : " << binaryDotted(ip) << "\n";
    cout << "  subnet mask    : " << ipToString(mask) << "  (" << binaryDotted(mask) << ")\n";
    cout << "  wildcard mask  : " << ipToString(~mask) << "\n";
    cout << "  network        : " << ipToString(network) << "\n";
    cout << "  broadcast      : " << ipToString(broadcast) << "\n";

    if (prefix >= 31) {
        cout << "  usable range   : " << ipToString(network) << " - " << ipToString(broadcast)
             << (prefix == 31 ? "  (point-to-point /31)" : "  (/32 single host)") << "\n";
        cout << "  usable hosts   : " << hosts << "\n";
    } else {
        cout << "  first host     : " << ipToString(network + 1) << "\n";
        cout << "  last host      : " << ipToString(broadcast - 1) << "\n";
        cout << "  usable hosts   : " << hosts << "   (2^" << (32 - prefix) << " - 2)\n";
    }
    cout << "  total addresses: " << addresses << "\n";
    cout << "  address class  : " << addressClass(ip)
         << (isPrivate(ip) ? "   private / RFC1918-style" : "   public") << "\n";
}

static bool parseCidr(const string& text, uint32_t& ip, int& prefix) {
    size_t slash = text.find('/');
    if (slash == string::npos) return false;
    string addr = text.substr(0, slash);
    string pfx  = text.substr(slash + 1);
    if (!parseIPv4(addr, ip)) return false;
    char* end = nullptr;
    long v = strtol(pfx.c_str(), &end, 10);
    if (!end || *end || v < 0 || v > 32) return false;
    prefix = (int)v;
    return true;
}

static void analyse(const string& input, int split) {
    uint32_t ip;
    int prefix;
    if (!parseCidr(input, ip, prefix)) {
        cout << "  bad input '" << input << "' - use a.b.c.d/prefix, e.g. 192.168.1.1/24\n";
        return;
    }

    printNetwork(ip, prefix);

    if (split > 1) {
        int bits = 0;
        while ((1 << bits) < split) ++bits;
        int subPrefix = prefix + bits;
        if (subPrefix > 32) {
            cout << "\n  cannot split /" << prefix << " into " << split << " subnets\n";
            return;
        }
        uint32_t mask = prefixMask(subPrefix);
        uint32_t base = ip & prefixMask(prefix);
        uint32_t step = (subPrefix == 32) ? 1 : (1u << (32 - subPrefix));

        cout << "\n  SPLIT INTO " << (1 << bits) << " EQUAL SUBNETS (/" << subPrefix << ")\n";
        cout << "  --------------------------------------------------------------\n";
        cout << "  #   network           mask              first host       last host        broadcast\n";
        for (int i = 0; i < (1 << bits); ++i) {
            uint32_t net = base + (uint32_t)i * step;
            uint32_t bcast = net | ~mask;
            cout << "  " << setw(2) << i + 1 << "  "
                 << left << setw(16) << ipToString(net)
                 << setw(18) << ipToString(mask)
                 << setw(17) << ipToString(net + 1)
                 << setw(17) << ipToString(bcast - 1)
                 << ipToString(bcast) << right << "\n";
        }
    }
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 15 : SUBNETTING AND IP ADDRESSING\n";
    cout << "=================================================================\n";

    int split = 1;
    string target;
    for (int i = 1; i < argc; ++i) {
        string a = argv[i];
        if (a == "--split" && i + 1 < argc) split = atoi(argv[++i]);
        else target = a;
    }

    if (!target.empty()) {
        analyse(target, split);
        return 0;
    }

    cout << "Enter address/prefix (e.g. 192.168.10.25/26) and optional split count.\n"
            "Format:  <ip>/<prefix> [subnets]      blank line quits.\n";
    string line;
    while (true) {
        cout << "\nsubnet> ";
        if (!getline(cin, line)) break;
        if (line.empty()) break;
        istringstream is(line);
        string cidr;
        int n = 1;
        is >> cidr;
        if (!(is >> n)) n = 1;
        analyse(cidr, n);
    }
    return 0;
}
