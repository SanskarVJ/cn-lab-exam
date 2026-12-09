# CN Lab

Computer Networks laboratory work — 16 C++ programs and 10 Cisco Packet Tracer
topologies, each experiment in its own `Exp NN ...` folder.

Built and published at **cnlab** on Vercel. This archive is the same content the
site serves, so everything works offline.

## What is inside

| Folder / file | Contents |
|---|---|
| `files/exp*.cpp` | the 16 C++ programs (C++17, single file each) |
| `files/*.pkt` | 10 Cisco Packet Tracer topologies (9.x) |
| `files/*_Steps.md` | step-by-step build guides for the five course labs |
| `files/exp02_network_commands.md` | hands-on guide: ping, ipconfig, arp, netstat, nslookup, route, tracert, nmap |
| `files/sample_capture.pcap` | 7-packet capture for the two packet analysers |
| `BUILD.md` | how to compile everything on Windows / Linux / macOS |

## Compile one program

```powershell
g++ -std=c++17 -O2 exp01_line_coding.cpp -o exp01.exe
.\exp01.exe 1011001
```

Sockets need `-lws2_32` on Windows and `-pthread` for the two chat programs on
Linux. Each program prints its own usage when run with no arguments.

## Experiment index

| # | Topic | File |
|---|---|---|
| 01 | Line coding schemes | `exp01_line_coding.cpp` |
| 02a | Wired + wireless LAN | `CN_EXP02a_Wired_Wireless_LAN.pkt` + steps |
| 02b | Switch + router configuration | `CN_EXP02b_Switch_Router_Config.pkt` + steps |
| 03 | Hamming code | `exp03_hamming_ascii.cpp` |
| 04 | CRC error detection | `exp04_crc.cpp` |
| 05 | Stop-and-wait ARQ | `exp05_stop_and_wait.cpp` |
| 06 | Go-Back-N | `exp06_go_back_n.cpp` |
| 07 | Selective repeat | `exp07_selective_repeat.cpp` |
| 08 | OSPFv2 (single area) | `CN_EXP08_OSPFv2.pkt` + steps |
| 09 | RIPv2 | `CN_EXP09_RIP.pkt` + steps |
| 10 | TCP hello + file transfer | `exp10_tcp_hello_file.cpp` |
| 11 | TCP calculator | `exp11_tcp_calculator.cpp` |
| 12 | TCP audio / video transfer | `exp12_tcp_media_transfer.cpp` |
| 13 | UDP file transfer | `exp13_udp_file_transfer.cpp` |
| 14 | Packet format analyser | `exp14_packet_analyzer.cpp` |
| 15 | Subnetting | `exp15_subnetting.cpp` + `CN_EXP15_Subnetting.pkt` |
| 16 | DNS lookup | `exp16_dns_lookup.cpp` |
| 17 | Detailed packet formats | `exp17_packet_formats.cpp` |
| 18 | Multithreaded TCP chat | `exp18_tcp_chat.cpp` |
| 19 | Multithreaded UDP chat | `exp19_udp_chat.cpp` |

### College lab manual set

The five `.pkt` files handed out for the college assignment set:

| Lab | Topic | File | Original name |
|---|---|---|---|
| 1 | Router + multiple PCs | `CN_Lab1_Router_Multiple_PC.pkt` | Lab 1 Router + Multiple PC (college Assignment 9).pkt |
| 2 | Subnetting | `CN_Lab2_Subnetting.pkt` | Lab2 PktTss Subnetting (CN25).pkt |
| 3 | VLAN + router on a stick | `CN_Lab3_VLAN_Router_on_a_Stick.pkt` | Lab 3 VLAN and Router on a Stick (CN22).pkt |
| 4 | OSPF | `CN_Lab4_OSPF.pkt` | Lab4_OSPF.pkt |
| 5 | RIP | `CN_Lab5_RIP.pkt` | Lab5_RIP.pkt |

## Verified before publishing

| Check | Result |
|---|---|
| All 16 programs compile with `-Wall` | 0 warnings |
| Hamming encode/decode + 1-bit correction | 4,864 / 4,864 |
| CRC verify + every single-bit error detected | 932 / 932 |
| TCP 1 MB file (MD5 before/after) | identical |
| TCP audio.wav / video.mp4 (MD5) | identical |
| UDP notes.txt, script.py, audio.wav, video.mp4 (MD5) | 4 / 4 identical |
| TCP calculator, 12 expressions | 12 / 12 |
| TCP chat, two clients, both directions | pass |
| UDP chat, two peers, both directions | pass |
| pcap parser, 7-packet capture | pass |

Packet Tracer topologies are opened with Packet Tracer 9.x. Wait ~30 s for STP
on the switch labs, then use the PC **Desktop → Command Prompt** or the device
**CLI** tab. `enable` has no password in these lab files.
