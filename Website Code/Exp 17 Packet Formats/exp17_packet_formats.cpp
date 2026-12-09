// ============================================================================
//  Experiment 17 - Detailed packet-format analysis of an Ethernet capture
//
//  Extends the Experiment 14 analyser with:
//    * a hex + ASCII dump of every frame
//    * bit-level decoding of the IPv4 and TCP header fields
//    * ARP and ICMP decoding
//  Same input format: a classic .pcap saved from Wireshark.
//
//  Build : g++ -std=c++17 -O2 exp17_packet_formats.cpp -o exp17
//  Run   : exp17 <capture.pcap> [--packet N] [--hex-limit bytes]
//          exp17 sample_capture.pcap --packet 2
// ============================================================================
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

static uint16_t be16(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
static uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t rd32(const uint8_t* p, bool swapped) {
    uint32_t v;
    memcpy(&v, p, 4);
    if (!swapped) return v;
    return ((v & 0xFF) << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00) | ((v >> 24) & 0xFF);
}

static string macToString(const uint8_t* p) {
    ostringstream os;
    os << hex << setfill('0');
    for (int i = 0; i < 6; ++i) { if (i) os << ':'; os << setw(2) << (int)p[i]; }
    return os.str();
}

static string ipToString(uint32_t v) {
    ostringstream os;
    os << ((v >> 24) & 0xFF) << '.' << ((v >> 16) & 0xFF) << '.'
       << ((v >> 8) & 0xFF) << '.' << (v & 0xFF);
    return os.str();
}

static string timestamp(uint32_t sec, uint32_t frac, bool nano) {
    time_t t = (time_t)sec;
    tm tmv{};
#ifdef _WIN32
    gmtime_s(&tmv, &t);
#else
    gmtime_r(&t, &tmv);
#endif
    ostringstream os;
    os << setfill('0') << setw(2) << tmv.tm_hour << ':' << setw(2) << tmv.tm_min << ':'
       << setw(2) << tmv.tm_sec << '.' << (nano ? setw(9) : setw(6)) << frac;
    return os.str();
}

struct PcapReader {
    ifstream file;
    bool swapped = false, nano = false, ok = false;
    uint32_t snaplen = 0, linkType = 0;

    bool open(const string& path) {
        file.open(path, ios::binary);
        if (!file) return false;
        uint8_t hdr[24];
        if (!file.read((char*)hdr, 24)) return false;
        uint32_t magic;
        memcpy(&magic, hdr, 4);
        if      (magic == 0xa1b2c3d4u) { swapped = false; nano = false; }
        else if (magic == 0xd4c3b2a1u) { swapped = true;  nano = false; }
        else if (magic == 0xa1b23c4du) { swapped = false; nano = true;  }
        else if (magic == 0x4d3cb2a1u) { swapped = true;  nano = true;  }
        else return false;
        snaplen  = rd32(hdr + 16, swapped);
        linkType = rd32(hdr + 20, swapped);
        ok = true;
        return true;
    }

    bool next(vector<uint8_t>& data, uint32_t& sec, uint32_t& frac, uint32_t& origLen) {
        uint8_t ph[16];
        if (!file.read((char*)ph, 16)) return false;
        sec = rd32(ph, swapped);
        frac = rd32(ph + 4, swapped);
        uint32_t incl = rd32(ph + 8, swapped);
        origLen = rd32(ph + 12, swapped);
        if (incl > 4 * 1024 * 1024) return false;
        data.resize(incl);
        return incl == 0 || (bool)file.read((char*)data.data(), incl);
    }
};

static size_t hexLimit = 96;

static void hexdump(const uint8_t* p, size_t n, const string& label) {
    cout << "  " << label << " (" << n << " bytes)\n";
    size_t limit = min(n, hexLimit);
    for (size_t i = 0; i < limit; i += 16) {
        cout << "    " << setw(4) << setfill('0') << hex << i << "  ";
        for (size_t j = 0; j < 16; ++j) {
            if (i + j < limit) cout << setw(2) << (int)p[i + j] << ' ';
            else               cout << "   ";
            if (j == 7) cout << ' ';
        }
        cout << " |";
        for (size_t j = 0; j < 16 && i + j < limit; ++j) {
            unsigned char c = p[i + j];
            cout << (isprint(c) ? (char)c : '.');
        }
        cout << "|\n";
    }
    if (n > limit) cout << "    ... " << (n - limit) << " more bytes omitted (--hex-limit)\n";
    cout << dec << setfill(' ');
}

static const char* tcpFlagNames(uint8_t f) {
    static char buf[64];
    buf[0] = 0;
    auto add = [](const char* s) { strcat(buf, s); strcat(buf, " "); };
    if (f & 0x01) add("FIN");
    if (f & 0x02) add("SYN");
    if (f & 0x04) add("RST");
    if (f & 0x08) add("PSH");
    if (f & 0x10) add("ACK");
    if (f & 0x20) add("URG");
    if (f & 0x40) add("ECE");
    if (f & 0x80) add("CWR");
    size_t len = strlen(buf);
    if (len) buf[len - 1] = 0;
    return buf;
}

static string protoName(uint8_t p) {
    switch (p) {
        case 1: return "ICMP"; case 2: return "IGMP"; case 6: return "TCP";
        case 17: return "UDP"; case 47: return "GRE"; default: return "unknown";
    }
}

static void dumpEthernet(const uint8_t* p, size_t n) {
    if (n < 14) { cout << "  frame too short\n"; return; }
    cout << "\n  --- Ethernet II header ---\n";
    cout << "    destination MAC : " << macToString(p) << "\n";
    cout << "    source MAC      : " << macToString(p + 6) << "\n";
    cout << "    EtherType       : 0x" << hex << setw(4) << setfill('0') << be16(p + 12) << dec << setfill(' ')
         << (be16(p + 12) == 0x0800 ? "  (IPv4)" :
             be16(p + 12) == 0x0806 ? "  (ARP)" :
             be16(p + 12) == 0x86DD ? "  (IPv6)" : "") << "\n";
}

static void dumpIPv4(const uint8_t* ip, size_t avail) {
    if (avail < 20) { cout << "  truncated IPv4 header\n"; return; }
    int version = ip[0] >> 4;
    int ihl = (ip[0] & 0x0F) * 4;
    int dscp = ip[1] >> 2, ecn = ip[1] & 3;
    int total = be16(ip + 2), id = be16(ip + 4);
    int flagsFrag = be16(ip + 6);
    int reserved = (flagsFrag >> 15) & 1, df = (flagsFrag >> 14) & 1, mf = (flagsFrag >> 13) & 1;
    int fragOff = flagsFrag & 0x1FFF;
    int ttl = ip[8];
    uint8_t proto = ip[9];
    int checksum = be16(ip + 10);

    cout << "\n  --- IPv4 header ---\n";
    cout << "    version " << version << " | IHL " << (ihl / 4) << " (" << ihl << " bytes)"
         << " | DSCP " << dscp << " | ECN " << ecn << "\n";
    cout << "    total length " << total << " | identification 0x" << hex << setfill('0')
         << setw(4) << id << dec << setfill(' ') << "\n";
    cout << "    flags: reserved=" << reserved << " DF=" << df << " MF=" << mf
         << " | fragment offset " << fragOff << "\n";
    cout << "    TTL " << ttl << " | protocol " << (int)proto << " (" << protoName(proto) << ")"
         << " | header checksum 0x" << hex << setw(4) << setfill('0') << checksum << dec << setfill(' ') << "\n";
    cout << "    source      " << ipToString(be32(ip + 12)) << "\n";
    cout << "    destination " << ipToString(be32(ip + 16)) << "\n";
}

static void dumpTCP(const uint8_t* tcp, size_t avail) {
    if (avail < 20) { cout << "  truncated TCP header\n"; return; }
    int off = (tcp[12] >> 4) * 4;
    uint8_t flags = tcp[13];
    cout << "\n  --- TCP header ---\n";
    cout << "    source port      " << be16(tcp) << "\n";
    cout << "    destination port " << be16(tcp + 2) << "\n";
    cout << "    sequence number  " << be32(tcp + 4) << "\n";
    cout << "    ack number       " << be32(tcp + 8) << (flags & 0x10 ? "  (valid)" : "  (not valid)") << "\n";
    cout << "    data offset      " << off << " bytes | reserved bits "
         << ((tcp[12] >> 1) & 0x07) << "\n";
    cout << "    flags            [" << tcpFlagNames(flags) << "]\n";
    cout << "    window size      " << be16(tcp + 14) << "\n";
    cout << "    checksum         0x" << hex << setfill('0') << setw(4) << be16(tcp + 16) << dec << setfill(' ') << "\n";
    cout << "    urgent pointer   " << be16(tcp + 18) << "\n";
}

static void dumpUDP(const uint8_t* udp, size_t avail) {
    if (avail < 8) { cout << "  truncated UDP header\n"; return; }
    cout << "\n  --- UDP header ---\n";
    cout << "    source port      " << be16(udp) << "\n";
    cout << "    destination port " << be16(udp + 2) << "\n";
    cout << "    length           " << be16(udp + 4) << " bytes (header + payload)\n";
    cout << "    checksum         0x" << hex << setfill('0') << setw(4) << be16(udp + 6)
         << dec << setfill(' ') << (be16(udp + 6) == 0 ? "  (not used)" : "") << "\n";
}

static void dumpARP(const uint8_t* a) {
    cout << "\n  --- ARP packet ---\n";
    cout << "    hardware type " << be16(a) << " | protocol type 0x" << hex << be16(a + 2) << dec << "\n";
    cout << "    hlen " << (int)a[4] << " | plen " << (int)a[5]
         << " | operation " << be16(a + 6) << (be16(a + 6) == 1 ? " (request)" : " (reply)") << "\n";
    cout << "    sender MAC  " << macToString(a + 8) << "\n";
    cout << "    sender IP   " << ipToString(be32(a + 14)) << "\n";
    cout << "    target MAC  " << macToString(a + 18) << "\n";
    cout << "    target IP   " << ipToString(be32(a + 24)) << "\n";
}

static void dumpICMP(const uint8_t* icmp, size_t avail) {
    if (avail < 8) { cout << "  truncated ICMP\n"; return; }
    cout << "\n  --- ICMP message ---\n";
    cout << "    type " << (int)icmp[0] << " | code " << (int)icmp[1]
         << " | checksum 0x" << hex << setfill('0') << setw(4) << be16(icmp + 2) << dec << setfill(' ') << "\n";
}

static void showPayload(const uint8_t* p, size_t n) {
    if (n == 0) { cout << "\n  --- payload ---\n    (empty)\n"; return; }
    cout << "\n  --- payload preview ---\n";
    ostringstream text;
    bool printable = true;
    for (size_t i = 0; i < min<size_t>(n, 128); ++i) {
        unsigned char c = p[i];
        if (!(isprint(c) || c == '\r' || c == '\n' || c == '\t')) { printable = false; break; }
    }
    if (printable) {
        for (size_t i = 0; i < min<size_t>(n, 512); ++i)
            text << ((p[i] == '\n' || p[i] == '\r') ? ' ' : (char)p[i]);
        cout << "    \"" << text.str() << "\"\n";
    } else {
        cout << "    binary data (" << n << " bytes)\n";
    }
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 17 : DETAILED PACKET FORMATS\n";
    cout << "=================================================================\n";

    if (argc < 2) {
        cout << "Usage: exp17 <capture.pcap> [--packet N] [--hex-limit bytes]\n";
        return 1;
    }
    string path = argv[1];
    int onlyPacket = 0;
    for (int i = 2; i < argc; ++i) {
        string a = argv[i];
        if (a == "--packet" && i + 1 < argc) onlyPacket = atoi(argv[++i]);
        else if (a == "--hex-limit" && i + 1 < argc) hexLimit = (size_t)atoi(argv[++i]);
    }

    PcapReader reader;
    if (!reader.open(path)) { cerr << "cannot open " << path << " (classic pcap only)\n"; return 1; }
    if (reader.linkType != 1) { cerr << "only Ethernet (link type 1) is supported\n"; return 1; }

    cout << "  capture: " << path << "   (Ethernet, " << (reader.nano ? "ns" : "us")
         << " timestamps)\n";

    vector<uint8_t> data;
    uint32_t sec, frac, origLen;
    int index = 0, shown = 0;

    while (reader.next(data, sec, frac, origLen)) {
        ++index;
        if (onlyPacket && index != onlyPacket) continue;
        ++shown;

        const uint8_t* p = data.data();
        size_t n = data.size();

        cout << "\n=================================================================\n";
        cout << "  PACKET #" << index << "   " << timestamp(sec, frac, reader.nano)
             << "   captured " << n << " of " << origLen << " bytes\n";
        cout << "=================================================================\n";

        hexdump(p, n, "frame");

        if (n < 14) continue;
        dumpEthernet(p, n);

        size_t off = 12;
        uint16_t et = be16(p + off);
        off += 2;
        while ((et == 0x8100 || et == 0x88a8) && off + 4 <= n) {
            cout << "\n  (802.1Q VLAN tag present)\n";
            et = be16(p + off + 2);
            off += 4;
        }

        if (et == 0x0800 && off + 20 <= n) {
            const uint8_t* ip = p + off;
            int ihl = (ip[0] & 0x0F) * 4;
            dumpIPv4(ip, n - off);
            if (ihl < 20 || off + ihl > n) { cout << "  bad IHL, stopping\n"; continue; }

            const uint8_t* l4 = ip + ihl;
            // Cut at the IP total length: anything after it is Ethernet padding.
            size_t ipEnd = min(n, off + (size_t)be16(ip + 2));
            size_t avail = ipEnd > (off + ihl) ? ipEnd - (off + ihl) : 0;
            if (ip[9] == 6) {
                dumpTCP(l4, avail);
                int tcpOff = avail >= 13 ? (l4[12] >> 4) * 4 : 0;
                showPayload(l4 + tcpOff, avail > (size_t)tcpOff ? avail - tcpOff : 0);
            } else if (ip[9] == 17) {
                dumpUDP(l4, avail);
                showPayload(l4 + 8, avail > 8 ? avail - 8 : 0);
            } else if (ip[9] == 1) {
                dumpICMP(l4, avail);
            } else {
                cout << "\n  (transport protocol " << (int)ip[9] << " not decoded)\n";
            }
        } else if (et == 0x0806 && off + 28 <= n) {
            dumpARP(p + off);
        } else {
            cout << "\n  (EtherType 0x" << hex << et << dec << " not decoded)\n";
        }
    }

    cout << "\n=================================================================\n";
    cout << "  " << shown << " packet(s) shown out of " << index << " in the capture\n";
    return 0;
}
