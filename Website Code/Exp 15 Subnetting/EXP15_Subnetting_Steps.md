# Experiment 15 — Subnetting and IP Addressing Scheme (192.168.1.0/24 → four /26)

**Aim:** To design an IP addressing scheme that divides the class C network
192.168.1.0/24 into equal subnets with a suitable mask, implement the scheme on a router
with three LAN segments, and verify host-to-host reachability across the subnets.

**Software:** Cisco Packet Tracer 9.0.1
**File:** `CN_EXP15_Subnetting.pkt`

---

## 1. Subnet design

Requirement: **3 LAN segments**, each with up to ~60 hosts.

| Mask | Bits borrowed | Block size | Subnets | Usable hosts/subnet |
|---|---|---|---|---|
| /25 | 1 | 128 | 2 | 126 |
| **/26** | **2** | **64** | **4** | **62** ← chosen |
| /27 | 3 | 32 | 8 | 30 |

**/26 = 255.255.255.192** gives 4 subnets of 62 usable hosts — enough for three LANs with
room to spare, and the smallest mask that satisfies the requirement.

| # | Subnet | Network address | First host | Last host | Broadcast | Used for |
|---|---|---|---|---|---|---|
| 0 | 192.168.1.0/26 | 192.168.1.0 | 192.168.1.1 | 192.168.1.62 | 192.168.1.63 | LAN-A (R1 G0/0) |
| 1 | 192.168.1.64/26 | 192.168.1.64 | 192.168.1.65 | 192.168.1.126 | 192.168.1.127 | LAN-B (R1 G0/1) |
| 2 | 192.168.1.128/26 | 192.168.1.128 | 192.168.1.129 | 192.168.1.190 | 192.168.1.191 | LAN-C (R1 G0/2) |
| 3 | 192.168.1.192/26 | 192.168.1.192 | 192.168.1.193 | 192.168.1.254 | 192.168.1.255 | spare |

How the numbers are obtained: with a /26 the block size is 2^(32−26) = **64**, so the
subnets start at 0, 64, 128, 192. The **network** address is the first address of each
block (host bits all 0) and the **broadcast** is the last (host bits all 1). Every host
address must lie strictly between them.

## 2. Devices required

| Qty | Device | Palette path | Model shown |
|---|---|---|---|
| 1 | Router | Routers | `2911` |
| 3 | Switch | Switches | `2960-24TT` (palette entry `2960 IOS15`) |
| 3 | PC | End Devices | `PC-PT` |

## 3. Addressing plan as implemented

| Device | Interface | IP address | Mask | Gateway |
|---|---|---|---|---|
| R1 | GigabitEthernet0/0 | 192.168.1.1 | 255.255.255.192 | — |
| R1 | GigabitEthernet0/1 | 192.168.1.65 | 255.255.255.192 | — |
| R1 | GigabitEthernet0/2 | 192.168.1.129 | 255.255.255.192 | — |
| PC0 | FastEthernet0 | 192.168.1.10 | 255.255.255.192 | 192.168.1.1 |
| PC1 | FastEthernet0 | 192.168.1.70 | 255.255.255.192 | 192.168.1.65 |
| PC2 | FastEthernet0 | 192.168.1.140 | 255.255.255.192 | 192.168.1.129 |

Each router interface uses the **first usable address** of its subnet; each PC uses an
address from the middle of its range.

---

## Step 1 — Create the file

`File → Save As …` → `CN_EXP15_Subnetting.pkt`.

## Step 2 — Place the devices

| Device | Approx. position (workspace X, Y) |
|---|---|
| Router0 | 560, 180 |
| Switch0 | 180, 340 |
| Switch1 | 560, 340 |
| Switch2 | 940, 340 |
| PC0 | 180, 500 |
| PC1 | 560, 500 |
| PC2 | 940, 500 |

## Step 3 — Cable the topology

All links are **Copper Straight-Through**.

| # | From | Port | To | Port |
|---|---|---|---|---|
| 1 | PC0 | FastEthernet0 | Switch0 | FastEthernet0/1 |
| 2 | Switch0 | FastEthernet0/3 | Router0 | GigabitEthernet0/0 |
| 3 | PC1 | FastEthernet0 | Switch1 | FastEthernet0/1 |
| 4 | Switch1 | FastEthernet0/3 | Router0 | GigabitEthernet0/1 |
| 5 | PC2 | FastEthernet0 | Switch2 | FastEthernet0/1 |
| 6 | Switch2 | FastEthernet0/3 | Router0 | GigabitEthernet0/2 |

The 2911 has three gigabit interfaces, so each subnet gets its own physical router port —
no VLANs or sub-interfaces are needed.

## Step 4 — Configure the router

Click **Router0** → **CLI**:

```
enable
configure terminal
hostname R1
interface gigabitEthernet0/0
 ip address 192.168.1.1 255.255.255.192
 no shutdown
 exit
interface gigabitEthernet0/1
 ip address 192.168.1.65 255.255.255.192
 no shutdown
 exit
interface gigabitEthernet0/2
 ip address 192.168.1.129 255.255.255.192
 no shutdown
 exit
end
write memory
```

> **Use the dotted-decimal mask `255.255.255.192`** (or `/26`), not `255.255.255.0`.
> With the wrong mask the router thinks two of the three subnets overlap and refuses the
> second address with `% 192.168.1.65 overlaps with GigabitEthernet0/0`.

## Step 5 — Configure the PCs

For each PC: click it → **Desktop → IP Configuration → Static**, then enter:

| PC | IP address | Subnet mask | Default gateway |
|---|---|---|---|
| PC0 | 192.168.1.10 | 255.255.255.192 | 192.168.1.1 |
| PC1 | 192.168.1.70 | 255.255.255.192 | 192.168.1.65 |
| PC2 | 192.168.1.140 | 255.255.255.192 | 192.168.1.129 |

The gateway must be the address of the router interface **in that PC's own subnet** —
e.g. PC1 (192.168.1.70) uses 192.168.1.65, not 192.168.1.1.

## Step 6 — Verify the routing table

On **R1**:

```
show ip interface brief
```

Expected — three interfaces up/up with the /26 addresses:

```
GigabitEthernet0/0     192.168.1.1      YES manual up   up
GigabitEthernet0/1     192.168.1.65     YES manual up   up
GigabitEthernet0/2     192.168.1.129    YES manual up   up
```

```
show ip route connected
```

Expected — three separate connected networks, proving the /26 split is in effect:

```
C    192.168.1.0/26 is directly connected, GigabitEthernet0/0
C    192.168.1.64/26 is directly connected, GigabitEthernet0/1
C    192.168.1.128/26 is directly connected, GigabitEthernet0/2
```

Because the router is directly attached to all three subnets, **no static route or routing
protocol is required** — this is the point of the experiment.

## Step 7 — Verify end-to-end connectivity

On **R1**:

```
ping 192.168.1.10
ping 192.168.1.70
ping 192.168.1.140
```

Expected: `!!!!!` (4/5 on the first attempt while ARP resolves).

From **PC0** → Desktop → Command Prompt:

```
ping 192.168.1.70
ping 192.168.1.140
```

Both must succeed (TTL 127 — one router hop).

Negative test that proves the mask is right — from PC0:

```
ping 192.168.1.200
```

This address belongs to the spare 192.168.1.192/26 subnet (and nothing is configured
there), so it fails at the last hop. If PC0 instead reports "Destination host
unreachable" from the gateway immediately, PC0's mask is wrong (it would think
192.168.1.200 is on-link).

## Step 8 — Observations

* Subnetting is a **logical** split: no extra hardware is needed, only the mask and the
  router interfaces.
* Wasting addresses: /26 gives 4 subnets but only 3 are used, and each subnet has 62
  usable addresses for a handful of hosts — that is the trade-off for simple, equal-sized
  subnets. A VLSM design would give each LAN only the size it needs.
* Broadcast domains: each router interface ends one broadcast domain, so a broadcast from
  PC0 is not forwarded to PC1's segment.

## Result

192.168.1.0/24 was divided into four /26 subnets (255.255.255.192) of 62 usable hosts
each. Three of them — 192.168.1.0/26, 192.168.1.64/26 and 192.168.1.128/26 — were
implemented on R1's three gigabit interfaces with the first usable address as the gateway.
`show ip route` lists three connected /26 networks, R1 pings all three PCs (4/5), and
PC0 reaches PC1 and PC2 across the router, confirming the addressing scheme works.
