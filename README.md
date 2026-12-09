# CN Lab Exam

Computer Networks lab exam material: runnable code, Packet Tracer configs, Wireshark captures and answer PDFs.

## Experiments (`CN Lab Run Code/`)

- Exp 01 Line Encoding
- Exp 02b Switch and Router
- Exp 03 Hamming Code
- Exp 04 CRC
- Exp 05 Stop and Wait
- Exp 06 Go Back N
- Exp 07 Selective Repeat
- Exp 08 OSPF
- Exp 09 RIP
- Exp 10a TCP Hello
- Exp 10b TCP File Transfer
- Exp 11 TCP Calculator
- Exp 12 TCP Audio and Video
- Exp 13 UDP File Transfer
- Exp 15 Subnetting
- Exp 16 DNS Lookup
- Exp 17 Packet Analyser
- Exp 18 TCP Chat
- Exp 19 UDP Chat

See `CN Lab Run Code/START HERE.txt` for what to type in each experiment, or double-click `RUN.bat` in a folder.

## Compile and run on Windows

```
g++ file.cpp -o file.exe -lws2_32
```

Start the server (or receiver) first, then the client (or sender), and enter `127.0.0.1` as the IP when both run on the same PC. On Linux use `CN Lab Run Code/compile_linux.sh`.

## Packet Tracer

Router and switch configs are in `CN Lab Exam Prep/packet tracer configs/`. Wireshark captures are in `CN Lab Exam Prep/wireshark captures/`.
