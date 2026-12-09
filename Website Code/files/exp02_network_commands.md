# Experiment 02 - Small network setup and hands-on networking commands

Computer Networks Lab · companion guide for the Packet Tracer files
`CN_EXP02a_Wired_Wireless_LAN.pkt` and `CN_EXP02b_Switch_Router_Config.pkt`.

---

## Part A - Wired and wireless LAN of 2 to 4 computers

### 1. Hardware you need

| Item | Quantity | Notes |
|---|---|---|
| PC / laptop with Ethernet NIC | 2-4 | on-board NIC or a PCIe/USB LAN card |
| Switch (or hub) | 1 | 5- or 8-port unmanaged switch is enough |
| Wireless access point | 1 | a home router in AP mode also works |
| Cat 5e / Cat 6 UTP cable | as needed | crimped straight-through |
| RJ-45 connectors + crimping tool | - | for cable preparation |

### 2. Preparing the cable (T568B straight-through)

Both ends use the same colour order:

```
pin 1  white-orange
pin 2  orange
pin 3  white-green
pin 4  blue
pin 5  white-blue
pin 6  green
pin 7  white-brown
pin 8  brown
```

*PC to switch* and *switch to AP* use **straight-through**. PC-to-PC directly
(no switch) needs a **crossover** cable - or use Auto-MDI/X ports, which most
modern NICs and switches support.

Test the cable with a cable tester: all eight LEDs must light in order on
both ends.

### 3. Install the LAN card (if it is not on-board)

1. Power off, unplug, open the case, insert the PCIe card, screw it in.
2. Boot; Windows installs the driver automatically (check Device Manager).
3. Connect the cable; the NIC LED should light and blink.

### 4. Configure the access point

1. Connect a PC to the AP with a cable, open `http://192.168.0.1` or
   `http://192.168.1.1` (address printed on the AP).
2. Set the AP mode to **Access Point** (not router) if the switch already
   provides the LAN.
3. Wireless settings:
   * SSID: `CN-LAB`
   * Security: WPA2-PSK (AES), password at least 8 characters
   * Channel: 1, 6 or 11 (2.4 GHz, non-overlapping)
4. DHCP: either leave DHCP on the AP, or use static addresses as below.
   Never run two DHCP servers on the same LAN.

### 5. IP address plan (static, same subnet)

| Device | IP address | Subnet mask | Gateway |
|---|---|---|---|
| PC1 (wired) | 192.168.1.10 | 255.255.255.0 | 192.168.1.1 |
| PC2 (wired) | 192.168.1.11 | 255.255.255.0 | 192.168.1.1 |
| PC3 (wireless) | 192.168.1.12 | 255.255.255.0 | 192.168.1.1 |
| PC4 (wireless) | 192.168.1.13 | 255.255.255.0 | 192.168.1.1 |
| AP / router | 192.168.1.1 | 255.255.255.0 | - |

Each address must be **unique** on the LAN. Set them in
*Settings > Network & Internet > Ethernet/Wi-Fi > IP assignment > Manual*
(Windows) or *nmcli / netplan* (Linux).

### 6. Verify connectivity

```powershell
ping 192.168.1.11          # PC1 -> PC2
ping 192.168.1.12          # PC1 -> wireless PC3
```

A reply with `time<1ms` and `TTL=128` means the two hosts are on the same
LAN. `Destination host unreachable` usually means a wrong subnet mask, a
wrong cable, or the wireless client is on a different SSID/VLAN.

---

## Part B - Networking commands (Windows and Linux)

Run these in **Command Prompt / PowerShell** (Windows) or a terminal
(Linux). Replace addresses with your own.

### ping - reachability and round-trip time

```powershell
ping 192.168.1.11
ping -n 10 8.8.8.8            # Windows: 10 echo requests
ping -c 10 8.8.8.8            # Linux
ping -l 1472 192.168.1.11     # Windows: payload size (MTU test)
```

Watch for: packet loss %, RTT min/avg/max, `TTL` (128 = Windows,
64 = Linux/router).

### pathping - per-hop loss and latency (Windows)

```powershell
pathping 8.8.8.8
```

Combines `tracert` and `ping`: shows every router and the loss/latency
statistics for each hop. Takes about a minute.

### ipconfig / ifconfig - interface configuration

```powershell
ipconfig                     # summary
ipconfig /all                # MAC address, DHCP, DNS servers
ipconfig /release            # drop the DHCP lease
ipconfig /renew              # get a new lease
ipconfig /flushdns           # clear the resolver cache

ifconfig                     # Linux
ip addr show                 # modern Linux
```

Record: IPv4 address, subnet mask, default gateway, physical address,
DHCP server, DNS servers.

### arp - IP to MAC mapping

```powershell
arp -a                       # ARP cache for all interfaces
arp -d 192.168.1.11          # delete one entry (admin)
arp -s 192.168.1.50 00-11-22-33-44-55   # static entry (admin)
```

The cache maps a known IPv4 address to the 48-bit Ethernet address. It is
populated by ARP request/reply frames (visible in Wireshark as `arp`).

### netstat - sockets and connections

```powershell
netstat -ano                 # all connections with PID
netstat -an | findstr :80    # Windows: filter a port
netstat -anp tcp             # Linux
netstat -r                   # routing table (same as route print)
```

Look for `LISTENING` (server waiting), `ESTABLISHED` (open connection),
`TIME_WAIT` (closed, waiting for late packets).

### nbtstat - NetBIOS over TCP/IP names (Windows)

```powershell
nbtstat -n                   # local NetBIOS names
nbtstat -A 192.168.1.11      # remote name table
nbtstat -c                   # name cache
```

Useful in older Windows workgroups; shows the NetBIOS name, type and the
suffix that identifies the service (00 = workstation, 20 = file server).

### nslookup - DNS queries

```powershell
nslookup google.com
nslookup google.com 8.8.8.8        # ask a specific DNS server
nslookup 8.8.8.8                   # reverse / PTR lookup
nslookup -type=MX gmail.com
nslookup -type=NS example.com
```

### route - routing table

```powershell
route print                        # Windows
route print -4
route add 10.10.0.0 mask 255.255.0.0 192.168.1.1    # admin
route delete 10.10.0.0

ip route                           # Linux
ip route add 10.10.0.0/16 via 192.168.1.1
```

The default route (`0.0.0.0/0`) is the gateway used when no more specific
route matches.

### tracert / traceroute - path to a destination

```powershell
tracert google.com                 # Windows
tracert -d 8.8.8.8                # do not resolve names
traceroute google.com              # Linux
traceroute -n 8.8.8.8
```

Uses increasing TTL values, so each router on the path replies with
`ICMP time exceeded`. `* * *` means that router does not answer (common,
not necessarily an error).

### nmap - port and host scanning

Install from <https://nmap.org/download.html> (Windows installer includes
Npcap). Only scan your own lab machines.

```powershell
nmap 192.168.1.0/24                 # which hosts are up
nmap -sT 192.168.1.10               # TCP connect scan of common ports
nmap -p 1-1024 192.168.1.10         # port range
nmap -sV 192.168.1.10               # service/version detection
nmap -O 192.168.1.10                # OS fingerprint
nmap -sn 192.168.1.0/24             # ping sweep only
```

Result states: `open` (service listening), `closed` (host up, port closed),
`filtered` (firewall dropped the probe).

---

## Part C - Switch and router configuration (Packet Tracer)

Open `CN_EXP02b_Switch_Router_Config.pkt`, then use the CLI tab.

### Switch: hostname, VLANs, access ports, trunk

```
enable
configure terminal
hostname SW1
vlan 10
 name STAFF
vlan 20
 name STUDENTS
exit

interface range fastEthernet 0/1-10
 switchport mode access
 switchport access vlan 10
exit

interface range fastEthernet 0/11-20
 switchport mode access
 switchport access vlan 20
exit

interface gigabitEthernet 0/1
 switchport mode trunk
 switchport trunk allowed vlan 10,20
exit
end
write memory
```

Check with `show vlan brief`, `show interfaces trunk`,
`show mac address-table`.

### Router: interface addresses and router-on-a-stick

```
enable
configure terminal
hostname R1
interface gigabitEthernet 0/0
 no shutdown
exit

interface gigabitEthernet 0/0.10
 encapsulation dot1Q 10
 ip address 192.168.10.1 255.255.255.0
exit

interface gigabitEthernet 0/0.20
 encapsulation dot1Q 20
 ip address 192.168.20.1 255.255.255.0
exit
end
write memory
```

### DHCP for the VLANs

```
configure terminal
ip dhcp pool STAFF
 network 192.168.10.0 255.255.255.0
 default-router 192.168.10.1
 dns-server 8.8.8.8
exit
ip dhcp pool STUDENTS
 network 192.168.20.0 255.255.255.0
 default-router 192.168.20.1
 dns-server 8.8.8.8
exit
```

### Save and verify

```
copy running-config startup-config
show ip interface brief
show ip route
show running-config
```

From a PC: `ipconfig /all`, then `ping` the gateway and the other VLAN.
In simulation mode you can step a packet through the switch and watch the
MAC table being learned.

---

## Deliverables to record in the journal

1. Labelled topology (screenshot of the Packet Tracer workspace).
2. IP address table with unique addresses.
3. Output of `ping`, `ipconfig /all`, `arp -a`, `netstat -ano`,
   `nslookup`, `tracert` and one `nmap` scan.
4. Switch `show vlan brief` and `show interfaces trunk`.
5. Router `show ip interface brief` and `show ip route`.
6. One Wireshark capture showing ARP request/reply and an ICMP echo.
