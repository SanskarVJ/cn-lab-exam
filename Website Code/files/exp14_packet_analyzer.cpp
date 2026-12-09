// ============================================================================
//  Experiment 14 - Analyse Ethernet / IP / TCP / UDP packet formats
//                  from a Wireshark (libpcap) capture file
//
//  Reads a classic .pcap file (the format Wireshark writes with
//  "File > Save As > Wireshark/tcpdump pcap"), walks the frame, and decodes
//  the header fields of Ethernet II, IPv4, TCP and UDP.
//
//  Build : g++ -std=c++17 -O2 exp14_packet_analyzer.cpp -o exp14
//  Run   : exp14 <capture.pcap> [--filter tcp|udp|ip|arp] [--packet N]
//          exp14 sample_capture.pcap
//
//  Generate a capture with Wireshark: start capture on your Wi-Fi/Ethernet,
//  run ping / a browser request / this lab's TCP client, stop, save as pcap.
// ============================================================================
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
#else
  #include <arpa/inet.h>
#endif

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

static string ipToString(uint32_t hostOrderIp) {
    uint32_t v = hostOrderIp;          // already in network bytes order on the wire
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
       << setw(2) << tmv.tm_sec << '.';
    if (nano) os << setw(9) << frac;
    else      os << setw(6) << frac;
    return os.str();
}

struct PcapReader {
    ifstream file;
    bool  swapped = false;
    bool  nano = false;
    uint32_t snaplen = 0;
    uint32_t linkType = 0;
    bool  ok = false;

    bool open(const string& path) {
        file.open(path, ios::binary);
        if (!file) return false;

        uint8_t hdr[24];
        if (!file.read((char*)hdr, 24)) return false;

        uint32_t magicNative;
        memcpy(&magicNative, hdr, 4);

        if      (magicNative == 0xa1b2c3d4u) { swapped = false; nano = false; }
        else if (magicNative == 0xd4c3b2a1u) { swapped = true;  nano = false; }
        else if (magicNative == 0xa1b23c4du) { swapped = false; nano = true;  }
        else if (magicNative == 0x4d3cb2a1u) { swapped = true;  nano = true;  }
        else { cerr << "not a classic pcap file (pcapng is not supported)\n"; return false; }

        snaplen  = rd32(hdr + 16, swapped);
        linkType = rd32(hdr + 20, swapped);
        ok = true;
        return true;
    }

    bool next(vector<uint8_t>& data, uint32_t& sec, uint32_t& frac, uint32_t& origLen) {
        uint8_t ph[16];
        if (!file.read((char*)ph, 16)) return false;
        sec     = rd32(ph, swapped);
        frac    = rd32(ph + 4, swapped);
        uint32_t incl = rd32(ph + 8, swapped);
        origLen = rd32(ph + 12, swapped);
        if (incl > 4 * 1024 * 1024) return false;
        data.resize(incl);
        return incl == 0 || (bool)file.read((char*)data.data(), incl);
    }
};

struct Stats {
    int total = 0, tcp = 0, udp = 0, icmp = 0, otherIp = 0, arp = 0, nonIp = 0;
    uint64_t bytes = 0;
};

static string protocolName(uint8_t proto) {
    switch (proto) {
        case 1:  return "ICMP";
        case 2:  return "IGMP";
        case 6:  return "TCP";
        case 17: return "UDP";
        case 47: return "GRE";
        case 50: return "ESP";
        case 51: return "AH";
        default: return "proto " + to_string(proto);
    }
}

static string tcpFlags(uint8_t f) {
    string s;
    if (f & 0x01) s += "FIN ";
    if (f & 0x02) s += "SYN ";
    if (f & 0x04) s += "RST ";
    if (f & 0x08) s += "PSH ";
    if (f & 0x10) s += "ACK ";
    if (f & 0x20) s += "URG ";
    if (f & 0x40) s += "ECE ";
    if (f & 0x80) s += "CWR ";
    if (!s.empty() && s.back() == ' ') s.pop_back();
    return s;
}

static string filter = "";

static bool wanted(const string& kind) {
    if (filter.empty()) return true;
    if (filter == "ip")   return kind != "ARP" && kind != "NON-IP";
    return filter == kind;
}

int main(int argc, char** argv) {
    cout << "=================================================================\n";
    cout << "  EXPERIMENT 14 : PACKET FORMAT ANALYSIS (Ethernet/IP/TCP/UDP)\n";
    cout << "=================================================================\n";

    if (argc < 2) {
        cout << "Usage: exp14 <capture.pcap> [--filter tcp|udp|ip|arp] [--packet N]\n";
        return 1;
    }

    string path = argv[1];
    int onlyPacket = 0;
    for (int i = 2; i < argc; ++i) {
        string a = argv[i];
        if (a == "--filter" && i + 1 < argc) filter = argv[++i];
        else if (a == "--packet" && i + 1 < argc) onlyPacket = atoi(argv[++i]);
    }
    for (char& c : filter) c = (char)tolower((unsigned char)c);

    PcapReader reader;
    if (!reader.open(path)) { cerr << "cannot open " << path << "\n"; return 1; }
    if (reader.linkType != 1) {
        cerr << "link type " << reader.linkType << " is not Ethernet (1); this tool only decodes Ethernet captures\n";
        return 1;
    }

    cout << "  capture  : " << path << "\n";
    cout << "  format   : classic pcap, " << (reader.nano ? "nanosecond" : "microsecond")
         << " timestamps, snaplen " << reader.snaplen << ", link type Ethernet\n\n";
    cout << "  #    time (UTC)          len  proto  summary\n";
    cout << "  -----------------------------------------------------------------------------\n";

    Stats stats;
    int index = 0;
    vector<uint8_t> data;
    uint32_t sec, frac, origLen;

    while (reader.next(data, sec, frac, origLen)) {
        ++index;
        stats.total++;
        stats.bytes += origLen;

        const uint8_t* p = data.data();
        size_t n = data.size();

        string kind = "NON-IP";
        string summary;
        ostringstream detail;

        if (n < 14) {
            summary = "truncated frame (" + to_string(n) + " bytes)";
        } else {
            string dst = macToString(p), src = macToString(p + 6);
            size_t off = 12;
            uint16_t et = be16(p + off);
            off += 2;
            while ((et == 0x8100 || et == 0x88a8) && off + 4 <= n) {
                et = be16(p + off + 2);
                off += 4;
            }

            detail << "      Ethernet II  " << src << " -> " << dst
                   << "  type 0x" << hex << setw(4) << setfill('0') << et << dec << setfill(' ');

            if (et == 0x0800 && off + 20 <= n) {
                const uint8_t* ip = p + off;
                int version = ip[0] >> 4;
                int ihl = (ip[0] & 0x0F) * 4;
                int totalLen = be16(ip + 2);
                uint8_t proto = ip[9];
                uint32_t srcIp = be32(ip + 12), dstIp = be32(ip + 16);
                string srcS = ipToString(srcIp), dstS = ipToString(dstIp);

                detail << "  (" << (et == 0x0800 ? "IPv4" : "?") << ")\n";
                detail << "      IPv4         " << srcS << " -> " << dstS
                       << "  TTL " << (int)ip[8] << "  proto " << (int)proto
                       << " (" << protocolName(proto) << ")  total " << totalLen << "\n";

                size_t l4 = off + ihl;
                if (version != 4 || ihl < 20 || l4 > n) {
                    kind = "OTHER-IP";
                    stats.otherIp++;
                    summary = "bad/truncated IPv4 header";
                } else if (proto == 6 && l4 + 20 <= n) {
                    const uint8_t* tcp = p + l4;
                    uint16_t sp = be16(tcp), dp = be16(tcp + 2);
                    uint32_t seq = be32(tcp + 4), ack = be32(tcp + 8);
                    int dataOff = (tcp[12] >> 4) * 4;
                    uint8_t flags = tcp[13];
                    uint16_t win = be16(tcp + 14);
                    // Use the IP total length so Ethernet padding is not counted.
                    size_t frameEnd = min(n, off + (size_t)totalLen);
                    size_t payload = (frameEnd > l4 + (size_t)dataOff) ? frameEnd - l4 - (size_t)dataOff : 0;

                    kind = "TCP";
                    stats.tcp++;
                    summary = srcS + ":" + to_string(sp) + " -> " + dstS + ":" + to_string(dp) +
                              "  [" + tcpFlags(flags) + "]  payload " + to_string(payload) + " B";
                    detail << "      TCP          " << sp << " -> " << dp
                           << "  seq " << seq << "  ack " << ack
                           << "  hdr " << dataOff << "  win " << win
                           << "  flags [" << tcpFlags(flags) << "]\n";
                } else if (proto == 17 && l4 + 8 <= n) {
                    const uint8_t* udp = p + l4;
                    uint16_t sp = be16(udp), dp = be16(udp + 2);
                    uint16_t len = be16(udp + 4), csum = be16(udp + 6);

                    kind = "UDP";
                    stats.udp++;
                    summary = srcS + ":" + to_string(sp) + " -> " + dstS + ":" + to_string(dp) +
                              "  len " + to_string(len);
                    detail << "      UDP          " << sp << " -> " << dp
                           << "  length " << len << "  checksum 0x" << hex << setw(4)
                           << setfill('0') << csum << dec << setfill(' ') << "\n";
                } else {
                    kind = "ICMP";
                    if (proto == 1) {
                        ++stats.icmp;
                        summary = "ICMP echo/other " + srcS + " -> " + dstS;
                    } else {
                        kind = "OTHER-IP";
                        ++stats.otherIp;
                        summary = protocolName(proto) + " " + srcS + " -> " + dstS;
                    }
                }
            } else if (et == 0x0806 && off + 8 <= n) {
                const uint8_t* arp = p + off;
                uint16_t op = be16(arp + 6);
                kind = "ARP";
                stats.arp++;
                summary = (op == 1 ? "request" : (op == 2 ? "reply" : "op " + to_string(op)));
                detail << "\n      ARP          " << summary << "\n";
            } else if (et == 0x86DD) {
                kind = "OTHER-IP";
                stats.otherIp++;
                summary = "IPv6 frame (not decoded here)";
                detail << "\n";
            } else {
                stats.nonIp++;
                summary = "unknown EtherType";
                detail << "\n";
            }
        }

        if (!wanted(kind)) continue;
        if (onlyPacket && index != onlyPacket) continue;

        cout << "  " << setw(4) << setfill('0') << index << setfill(' ')
             << "  " << timestamp(sec, frac, reader.nano)
             << "  " << setw(4) << n
             << "  " << left << setw(7) << kind << right
             << "  " << summary << "\n";
        cout << detail.str();
    }

    cout << "\n  -----------------------------------------------------------------------------\n";
    cout << "  SUMMARY\n";
    cout << "    packets total : " << stats.total << "   (" << stats.bytes << " bytes)\n";
    cout << "    TCP / UDP     : " << stats.tcp << " / " << stats.udp << "\n";
    cout << "    ICMP          : " << stats.icmp << "\n";
    cout << "    other IP      : " << stats.otherIp << "\n";
    cout << "    ARP / non-IP  : " << stats.arp << " / " << stats.nonIp << "\n";
    cout << "\n  Header layout recap (bytes):\n";
    cout << "    Ethernet II : dst MAC 6 | src MAC 6 | EtherType 2                = 14\n";
    cout << "    IPv4        : ver/IHL 1 | DSCP/ECN 1 | total 2 | id 2 | flags/frag 2\n";
    cout << "                  TTL 1 | proto 1 | checksum 2 | src 4 | dst 4        = 20\n";
    cout << "    TCP         : sport 2 | dport 2 | seq 4 | ack 4 | offset/res 1\n";
    cout << "                  flags 1 | window 2 | checksum 2 | urgent 2         = 20\n";
    cout << "    UDP         : sport 2 | dport 2 | length 2 | checksum 2          = 8\n";
    return 0;
}
