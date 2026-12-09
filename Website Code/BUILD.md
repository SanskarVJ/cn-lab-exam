# CN Lab — build & run notes

Computer Networks laboratory · 16 C++ programs + 5 Cisco Packet Tracer labs.

Everything below was compiled with **g++ 15.2 (MinGW/MSYS2) `-std=c++17 -O2 -Wall`**
with zero warnings and exercised on Windows 11. The socket programs also build
with g++/clang++ on Linux and macOS.

---

## Folder layout

```
files/
  exp01_line_coding.cpp            exp12_tcp_media_transfer.cpp
  exp02_network_commands.md        exp13_udp_file_transfer.cpp
  exp03_hamming_ascii.cpp          exp14_packet_analyzer.cpp
  exp04_crc.cpp                    exp15_subnetting.cpp
  exp05_stop_and_wait.cpp          exp16_dns_lookup.cpp
  exp06_go_back_n.cpp              exp17_packet_formats.cpp
  exp07_selective_repeat.cpp       exp18_tcp_chat.cpp
  exp10_tcp_hello_file.cpp         exp19_udp_chat.cpp
  exp11_tcp_calculator.cpp         sample_capture.pcap
  CN_EXP02a_Wired_Wireless_LAN.pkt CN_EXP08_OSPFv2.pkt  CN_EXP15_Subnetting.pkt
  CN_EXP02b_Switch_Router_Config.pkt CN_EXP09_RIP.pkt
  CN_Lab1_Router_Multiple_PC.pkt   CN_Lab4_OSPF.pkt
  CN_Lab2_Subnetting.pkt           CN_Lab5_RIP.pkt
  CN_Lab3_VLAN_Router_on_a_Stick.pkt
  EXP02a_Wired_Wireless_LAN_Steps.md  EXP08_OSPFv2_Steps.md  EXP15_Subnetting_Steps.md
  EXP02b_Switch_Router_Config_Steps.md EXP09_RIP_Steps.md
```

## Windows (MinGW / MSYS2)

```powershell
# no sockets
g++ -std=c++17 -O2 exp01_line_coding.cpp -o exp01.exe
.\exp01.exe 1011001

# sockets need the Winsock library
g++ -std=c++17 -O2 exp10_tcp_hello_file.cpp -o exp10.exe -lws2_32
.\exp10.exe server 8080
.\exp10.exe client 127.0.0.1 8080 hello Siddesh
```

If `g++` is not on PATH, use the MSYS2 MinGW shell or add
`C:\msys64\mingw64\bin` to PATH.

## Linux / macOS

```bash
g++ -std=c++17 -O2 exp01_line_coding.cpp -o exp01
./exp01 1011001

g++ -std=c++17 -O2 exp18_tcp_chat.cpp -o exp18 -pthread
./exp18 server 5050
./exp18 client 127.0.0.1 5050 alice
```

Sockets on Linux/macOS need no extra library; threaded programs need `-pthread`.

## Running a two-machine test (true peer-to-peer)

1. Connect both machines to the same Wi-Fi / switch.
2. Server machine: `ipconfig` (Windows) or `ip a` / `ifconfig` (Linux) to get its
   LAN IPv4 address, e.g. `192.168.1.10`.
3. Start the server: `exp10 server 8080 received`.
4. Client machine: `exp10 client 192.168.1.10 8080 send video.mp4`.
5. Allow the program through the firewall the first time Windows asks.

Same pattern for ports 9090 (calculator), 7070 (media), 6060 (UDP files),
5050 (TCP chat) and 9301/9302 (UDP chat).

## Wireshark filters used in the lab

| Experiment | Filter |
|---|---|
| 10 TCP hello / file | `tcp.port == 8080` |
| 11 TCP calculator | `tcp.port == 9090` |
| 12 TCP media | `tcp.port == 7070` |
| 13 UDP file transfer | `udp.port == 6060` |
| 14 / 17 packet formats | `arp or icmp or tcp or udp` |
| 18 TCP chat | `tcp.port == 5050` |
| 19 UDP chat | `udp.port == 9301 or udp.port == 9302` |

Use **Follow → TCP Stream** (or **UDP Stream**) to show the application data,
and **Statistics → Protocol Hierarchy** for the packet-format experiment.

## Built-in self tests

```bash
./exp03 --selftest     # 4,864 Hamming checks (7- and 8-bit ASCII)
./exp04 --selftest     # 932 CRC checks (CRC-8, CRC-16, CRC-32, 1-bit errors)
```

## What was verified before publishing

| Check | Result |
|---|---|
| All 16 programs compile with `-Wall` | 0 warnings |
| Hamming encode/decode + 1-bit correction | 4,864/4,864 |
| CRC verify + every single-bit error detected | 932/932 |
| TCP 1 MB file (MD5 before/after) | identical |
| TCP audio.wav / video.mp4 (MD5) | identical |
| UDP notes.txt, script.py, audio.wav, video.mp4 (MD5) | 4/4 identical |
| TCP calculator (ADD…LOG, SIN 30, ASIN 0.5) | 12/12 |
| TCP chat, two clients, both directions | pass |
| UDP chat, two peers, both directions | pass |
| pcap parser, 7-packet capture (Ethernet/IP/TCP/UDP/ARP/ICMP) | pass |

## Packet Tracer

Open any `.pkt` with Cisco Packet Tracer 9.x, give the topology ~30 s for STP,
then use the PC **Desktop → Command Prompt** or the device **CLI** tab. Each
`.pkt` has a matching `*_Steps.md` with the exact device list, cabling table,
CLI commands and expected `show` output.

## Notes

* The file-transfer programs store received files in `received/`,
  `received_media/` or `received_udp/` next to the executable.
* Checksums use FNV-1a 64-bit — enough to prove the payload arrived unchanged.
* The pcap readers accept classic `.pcap` files (Wireshark: *File → Save As →
  Wireshark/tcpdump pcap*). `pcapng` is not supported by the minimal parser;
  convert it first.
* `sample_capture.pcap` contains 7 packets (TCP handshake + HTTP, UDP DNS,
  ICMP echo, ARP request) so the analysers can be tried without a capture.
