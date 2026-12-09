# CN Lab — Cisco Packet Tracer Assignments

Packet Tracer 9.0.1 lab files for the Cisco portion of the CN experiment list.
Open a `.pkt`, let the links go green (STP takes ~30 s on the switches), then ping from
a PC's **Desktop → Command Prompt** or from the router's **CLI**.

| File | Experiment | Step-by-step procedure |
|---|---|---|
| `CN_EXP02a_Wired_Wireless_LAN.pkt` | 2a — wired (hub + switch) and wireless (AP) LAN | `EXP02a_Wired_Wireless_LAN_Steps.md` |
| `CN_EXP02b_Switch_Router_Config.pkt` | 2b — switch VLAN + router interface configuration | `EXP02b_Switch_Router_Config_Steps.md` |
| `CN_EXP08_OSPFv2.pkt` | 8 — single-area OSPFv2 between two routers | `EXP08_OSPFv2_Steps.md` |
| `CN_EXP09_RIP.pkt` | 9 — RIPv2 between two routers | `EXP09_RIP_Steps.md` |
| `CN_EXP15_Subnetting.pkt` | 15 — subnetting 192.168.1.0/24 into /26 networks | `EXP15_Subnetting_Steps.md` |

Each `*_Steps.md` file is a complete build-and-verify procedure: device list, cabling
table with exact ports, every CLI command in order, the expected `show` output, and the
ping tests to prove it works. Use them to rebuild a lab from scratch or to write the
record.

Common credentials: routers `enable` has **no password** (lab default).

---

## 2a — Wired and Wireless LAN

Two LAN segments in one broadcast domain (192.168.0.0/24): a hub segment and a switch
segment, plus a wireless segment hanging off the switch.

```
 PC0 .11 ─┐
          ├─ Hub0 ── Fa0 ── Switch0 ── Fa0/2 ── PC2 .13
 PC1 .12 ─┘              │        └─── Fa0/3 ── PC3 .14
                         └── Fa0/4 ── Access Point0 ))) Laptop0 .15
```

| Device | Interface | Address |
|---|---|---|
| PC0 | FastEthernet0 | 192.168.0.11/24 |
| PC1 | FastEthernet0 | 192.168.0.12/24 |
| PC2 | FastEthernet0 | 192.168.0.13/24 |
| PC3 | FastEthernet0 | 192.168.0.14/24 |
| Laptop0 | Wireless0 (WPC300N) | 192.168.0.15/24, SSID `Default` |

No gateway — every host is in the same subnet. Physical wiring:

| From | Port | To | Port |
|---|---|---|---|
| PC0 | Fa0 | Hub0 | Fa0 |
| PC1 | Fa0 | Hub0 | Fa1 |
| Hub0 | Fa2 | Switch0 | Fa0/1 |
| PC2 | Fa0 | Switch0 | Fa0/2 |
| PC3 | Fa0 | Switch0 | Fa0/3 |
| Switch0 | Fa0/4 | Access Point0 | Port 0 |

**What to demonstrate:** the hub repeats every frame to all of its ports (one collision
domain), the switch forwards only to the destination port (one collision domain per
port), and the AP bridges the wireless client into the same LAN.

**Verified:** Laptop0 `ping 192.168.0.11` → 4/4 replies, 0% loss (wireless → AP →
switch → hub → PC0).

> The laptop needed the `WPC300N` wireless module fitted on the **Physical** tab
> (power the laptop off, drag the module into the slot) before `Wireless0` appeared.

---

## 2b — Switch and Router Configuration

```
 PC0 .11 ─┐
 PC1 .12 ─┼─ Switch0 (S1, VLAN 10 SALES) ── Fa0/4 ── Router0 (R1) G0/0
 PC2 .13 ─┘
```

| Device | Interface | Address |
|---|---|---|
| R1 | GigabitEthernet0/0 | 192.168.10.1/24 |
| PC0 | Fa0 | 192.168.10.11/24, gw 192.168.10.1 |
| PC1 | Fa0 | 192.168.10.12/24, gw 192.168.10.1 |
| PC2 | Fa0 | 192.168.10.13/24, gw 192.168.10.1 |

Switch (hostname `S1`), ports Fa0/1–Fa0/4 (PC0→Fa0/1, PC1→Fa0/2, PC2→Fa0/3, router→Fa0/4):

```
vlan 10
 name SALES
exit
interface range fastEthernet0/1 - 4
 switchport mode access
 switchport access vlan 10
exit
interface gigabitEthernet0/1
 switchport mode trunk
exit
```

Router (hostname `R1`):

```
interface gigabitEthernet0/0
 ip address 192.168.10.1 255.255.255.0
 no shutdown
```

**Verified:** `ping` from R1 to .11/.12/.13 → 4/5 each (the first packet is lost while
ARP resolves the MAC address — normal).

---

## 8 — Single-Area OSPFv2

```
 PC0 .10 ── Switch0 ── G0/0  R1  G0/1 ──10.0.0.0/30── G0/1  R2  G0/0 ── Switch1 ── PC1 .10
                      192.168.10.1/24              10.0.0.2/30        192.168.20.1/24
```

| Device | Interface | Address |
|---|---|---|
| R1 | G0/0 | 192.168.10.1/24 |
| R1 | G0/1 | 10.0.0.1/30 |
| R2 | G0/0 | 192.168.20.1/24 |
| R2 | G0/1 | 10.0.0.2/30 |
| PC0 | Fa0 | 192.168.10.10/24, gw 192.168.10.1 |
| PC1 | Fa0 | 192.168.20.10/24, gw 192.168.20.1 |

R1:

```
interface gigabitEthernet0/0
 ip address 192.168.10.1 255.255.255.0
 no shutdown
interface gigabitEthernet0/1
 ip address 10.0.0.1 255.255.255.252
 no shutdown
router ospf 1
 network 192.168.10.0 0.0.0.255 area 0
 network 10.0.0.0 0.0.0.3 area 0
```

R2 is identical with `192.168.20.1` / `10.0.0.2` and its own two `network` statements.
The router-to-router link is a **cross-over** cable.

**Verified on R2:** `show ip ospf neighbor` → state **FULL** with 10.0.0.1;
`show ip route ospf` → `O 192.168.10.0/24 [110/2] via 10.0.0.1`;
`ping 192.168.20.10` from R1 → 4/5.

---

## 9 — RIPv2

Same two-router shape, different addressing:

| Device | Interface | Address |
|---|---|---|
| R1 | G0/0 | 172.16.1.1/24 |
| R1 | G0/1 | 172.16.0.1/30 |
| R2 | G0/0 | 172.16.2.1/24 |
| R2 | G0/1 | 172.16.0.2/30 |
| PC0 | Fa0 | 172.16.1.10/24, gw 172.16.1.1 |
| PC1 | Fa0 | 172.16.2.10/24, gw 172.16.2.1 |

R1:

```
router rip
 version 2
 no auto-summary
 network 172.16.0.0
 network 172.16.1.0
```

R2 uses `network 172.16.0.0` and `network 172.16.2.0`.

**Verified on R2:** `show ip protocols` → RIPv2, auto-summary off;
`show ip route rip` → `R 172.16.1.0/24 [120/1] via 172.16.0.1`;
`ping 172.16.1.1` from R2 → 5/5, `ping 172.16.2.10` from R1 → 4/5.

---

## 15 — Subnetting 192.168.1.0/24 into /26

Mask `255.255.255.192`, block size 64, so four subnets of 62 usable hosts:

| Subnet | Network | Usable range | Broadcast | Router interface |
|---|---|---|---|---|
| 0 | 192.168.1.0/26 | .1 – .62 | .63 | G0/0 = .1 |
| 1 | 192.168.1.64/26 | .65 – .126 | .127 | G0/1 = .65 |
| 2 | 192.168.1.128/26 | .129 – .190 | .191 | G0/2 = .129 |
| 3 | 192.168.1.192/26 | .193 – .254 | .255 | (spare) |

```
 PC0 .10 ── Switch0 ── G0/0 .1
 PC1 .70 ── Switch1 ── G0/1 .65    R1
 PC2 .140 ─ Switch2 ── G0/2 .129
```

| Device | IP | Mask | Gateway |
|---|---|---|---|
| PC0 | 192.168.1.10 | 255.255.255.192 | 192.168.1.1 |
| PC1 | 192.168.1.70 | 255.255.255.192 | 192.168.1.65 |
| PC2 | 192.168.1.140 | 255.255.255.192 | 192.168.1.129 |

Router interfaces:

```
interface gigabitEthernet0/0
 ip address 192.168.1.1 255.255.255.192
interface gigabitEthernet0/1
 ip address 192.168.1.65 255.255.255.192
interface gigabitEthernet0/2
 ip address 192.168.1.129 255.255.255.192
```

The router is directly connected to all three subnets, so no routing protocol or static
route is needed — `show ip route` lists three `C` entries.

**Verified:** `show ip route connected` → three /26 networks;
`ping` from R1 to .10/.70/.140 → 4/5 each.

---

## Notes

- Device names are PT defaults: `PC0`…, `Switch0`…, `Router0`…, `Hub0`, `Access Point0`
  (the AP's name contains a space), `Laptop0`.
- Switches are **2960-24TT** (palette model `2960 IOS15`), routers are **2911**.
- If a ping fails the first time, run it twice: the first ICMP packet is dropped while
  ARP resolves.
- `write memory` was run on every router, so the configs persist with the file.
