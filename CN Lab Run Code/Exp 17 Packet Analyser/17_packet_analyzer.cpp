// Exp 17: read a capture saved from Wireshark (.pcap) and print Ethernet, IP, TCP, UDP headers
#include <cstdio>
#include <cstring>
#include <iostream>
using namespace std;
typedef unsigned char u8;
typedef unsigned int u32;

// numbers inside packets are big-endian (network byte order)
u32 get16(u8 *p) { return p[0] * 256 + p[1]; }
u32 get32(u8 *p) { return get16(p) * 65536u + get16(p + 2); }

void ethernet(u8 *p) {
    printf("ETHERNET  Dest MAC %02x:%02x:%02x:%02x:%02x:%02x   Src MAC %02x:%02x:%02x:%02x:%02x:%02x   Type 0x%04x\n",
           p[0], p[1], p[2], p[3], p[4], p[5], p[6], p[7], p[8], p[9], p[10], p[11], get16(p + 12));
}
void ip(u8 *p) {
    printf("IP        Version %d   Header %d bytes   Total length %u   ID %u   TTL %d   Protocol %d   Checksum 0x%04x\n",
           p[0] >> 4, (p[0] & 15) * 4, get16(p + 2), get16(p + 4), p[8], p[9], get16(p + 10));
    printf("          Src IP %d.%d.%d.%d   Dest IP %d.%d.%d.%d\n",
           p[12], p[13], p[14], p[15], p[16], p[17], p[18], p[19]);
}
void tcp(u8 *p) {
    printf("TCP       Src port %u   Dest port %u   Seq %u   Ack %u\n",
           get16(p), get16(p + 2), get32(p + 4), get32(p + 8));
    printf("          Header %d bytes   Flags:%s%s%s%s%s%s   Window %u   Checksum 0x%04x\n", (p[12] >> 4) * 4,
           p[13] & 32 ? " URG" : "", p[13] & 16 ? " ACK" : "", p[13] & 8 ? " PSH" : "",
           p[13] & 4 ? " RST" : "", p[13] & 2 ? " SYN" : "", p[13] & 1 ? " FIN" : "",
           get16(p + 14), get16(p + 16));
}
void udp(u8 *p) {
    printf("UDP       Src port %u   Dest port %u   Length %u   Checksum 0x%04x\n",
           get16(p), get16(p + 2), get16(p + 4), get16(p + 6));
}

int main() {
    char file[300];
    cout << "Capture file (.pcap): ";
    cin.getline(file, 300);
    FILE *f = fopen(file, "rb");
    if (!f) { cout << "File not found\n"; return 1; }

    u32 gh[6];                                   // global header = 24 bytes
    if (fread(gh, 4, 6, f) != 6 || (gh[0] != 0xa1b2c3d4 && gh[0] != 0xa1b23c4d)) {
        cout << "Not a .pcap file. In Wireshark use File > Save As > type 'Wireshark/tcpdump - pcap'\n";
        return 1;
    }
    int link = gh[5];                            // 1 = Ethernet, 0 = Windows loopback adapter
    u32 ph[4];                                   // packet header = 16 bytes
    static u8 b[70000];
    int no = 0, nTcp = 0, nUdp = 0, nOther = 0;
    while (fread(ph, 4, 4, f) == 4) {            // ph[2] = number of bytes saved
        if (ph[2] > sizeof(b) || fread(b, 1, ph[2], f) != ph[2]) break;
        printf("\n----- Packet %d (%u bytes) -----\n", ++no, ph[3]);
        int off; bool isIp;
        if (link == 1) { ethernet(b); off = 14; isIp = get16(b + 12) == 0x0800; }
        else           { off = 4; isIp = (b[4] >> 4) == 4; }    // loopback has no Ethernet header
        if (!isIp) { printf("Not an IPv4 packet (0x0806 = ARP, 0x86dd = IPv6)\n"); nOther++; continue; }
        ip(b + off);
        u8 *t = b + off + (b[off] & 15) * 4;     // skip the IP header
        int proto = b[off + 9];
        if (proto == 6)       { tcp(t); nTcp++; }
        else if (proto == 17) { udp(t); nUdp++; }
        else { printf("Other protocol %d (1 = ICMP)\n", proto); nOther++; }
    }
    printf("\nTotal %d packets: TCP %d, UDP %d, others %d\n", no, nTcp, nUdp, nOther);
    fclose(f);
    return 0;
}
