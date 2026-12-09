# Experiment 8 — Single-Area OSPFv2 Configuration

**Aim:** To configure single-area OSPFv2 (area 0) on two Cisco 2911 routers connected by a
serial-style point-to-point link, and to verify that each router learns the other's LAN
route dynamically and that the end hosts can communicate.

**Software:** Cisco Packet Tracer 9.0.1
**File:** `CN_EXP08_OSPFv2.pkt`

---

## Devices required

| Qty | Device | Palette path | Model shown |
|---|---|---|---|
| 2 | Router | Routers | `2911` |
| 2 | Switch | Switches | `2960-24TT` (palette entry `2960 IOS15`) |
| 2 | PC | End Devices | `PC-PT` |

## Addressing plan

| Device | Interface | IP address | Mask | Gateway |
|---|---|---|---|---|
| R1 | GigabitEthernet0/0 | 192.168.10.1 | 255.255.255.0 | — |
| R1 | GigabitEthernet0/1 | 10.0.0.1 | 255.255.255.252 | — |
| R2 | GigabitEthernet0/0 | 192.168.20.1 | 255.255.255.0 | — |
| R2 | GigabitEthernet0/1 | 10.0.0.2 | 255.255.255.252 | — |
| PC0 | FastEthernet0 | 192.168.10.10 | 255.255.255.0 | 192.168.10.1 |
| PC1 | FastEthernet0 | 192.168.20.10 | 255.255.255.0 | 192.168.20.1 |

The **10.0.0.0/30** link gives exactly two usable addresses (10.0.0.1 and 10.0.0.2).

---

## Step 1 — Create the file

`File → Save As …` → `CN_EXP08_OSPFv2.pkt`.

## Step 2 — Place the devices

| Device | Approx. position (workspace X, Y) |
|---|---|
| PC0 | 180, 520 |
| Switch0 | 180, 360 |
| Router0 | 180, 200 |
| Router1 | 760, 200 |
| Switch1 | 760, 360 |
| PC1 | 760, 520 |

## Step 3 — Cable the topology

| # | Cable type | From | Port | To | Port |
|---|---|---|---|---|---|
| 1 | Copper Straight-Through | PC0 | FastEthernet0 | Switch0 | FastEthernet0/1 |
| 2 | Copper Straight-Through | Switch0 | FastEthernet0/3 | Router0 | GigabitEthernet0/0 |
| 3 | **Copper Cross-Over** | Router0 | GigabitEthernet0/1 | Router1 | GigabitEthernet0/1 |
| 4 | Copper Straight-Through | Router1 | GigabitEthernet0/0 | Switch1 | FastEthernet0/3 |
| 5 | Copper Straight-Through | Switch1 | FastEthernet0/1 | PC1 | FastEthernet0 |

> Router-to-router is **cross-over** (both ends are like devices). Switch-to-router and
> switch-to-PC are **straight-through**.

## Step 4 — Configure R1

Click **Router0** → **CLI**:

```
enable
configure terminal
hostname R1
interface gigabitEthernet0/0
 ip address 192.168.10.1 255.255.255.0
 no shutdown
 exit
interface gigabitEthernet0/1
 ip address 10.0.0.1 255.255.255.252
 no shutdown
 exit
router ospf 1
 network 192.168.10.0 0.0.0.255 area 0
 network 10.0.0.0 0.0.0.3 area 0
 exit
end
write memory
```

**Wildcard masks:** `0.0.0.255` matches a /24, `0.0.0.3` matches a /30.
`router ospf 1` — `1` is the local process ID and is *not* required to match on the
neighbour.

## Step 5 — Configure R2

Click **Router1** → **CLI**:

```
enable
configure terminal
hostname R2
interface gigabitEthernet0/0
 ip address 192.168.20.1 255.255.255.0
 no shutdown
 exit
interface gigabitEthernet0/1
 ip address 10.0.0.2 255.255.255.252
 no shutdown
 exit
router ospf 1
 network 192.168.20.0 0.0.0.255 area 0
 network 10.0.0.0 0.0.0.3 area 0
 exit
end
write memory
```

## Step 6 — Configure the PCs

* **PC0** → Desktop → IP Configuration → Static: `192.168.10.10` / `255.255.255.0` /
  gateway `192.168.10.1`.
* **PC1** → Desktop → IP Configuration → Static: `192.168.20.10` / `255.255.255.0` /
  gateway `192.168.20.1`.

## Step 7 — Verify the OSPF adjacency

On **R2**:

```
show ip ospf neighbor
```

Expected — the neighbour is `FULL` (wait ~30 s after the last `no shutdown` if it shows
`INIT` or nothing at all):

```
Neighbor ID     Pri   State           Dead Time   Address         Interface
10.0.0.1          1   FULL/DR         00:00:38    10.0.0.1        GigabitEthernet0/1
```

```
show ip route ospf
```

Expected — R2 has learned R1's LAN with an OSPF code `O`, administrative distance 110,
metric 2 (two links at cost 1):

```
O    192.168.10.0/24 [110/2] via 10.0.0.1, 00:02:31, GigabitEthernet0/1
```

The mirror image appears on R1: `O 192.168.20.0/24 [110/2] via 10.0.0.2`.

```
show ip protocols
```

Expected: `Routing Protocol is "ospf 1"`, `Router ID 10.0.0.2`, and the two networks
listed for `area 0`.

## Step 8 — Verify end-to-end connectivity

On **R1**:

```
ping 192.168.20.10
```

Expected: `!!!!!` (4/5 on the first attempt — the first ICMP echo is dropped while ARP
resolves PC1's MAC; repeat for 5/5).

From **PC0** → Desktop → Command Prompt:

```
ping 192.168.20.10
```

Expected: 4/4 or 3/4 replies with TTL 127 (one hop through two routers).

## Step 9 — Optional observations

* `show ip ospf interface brief` — cost 1 on both gigabit interfaces, area 0.
* Shut down R1's G0/1 (`shutdown`) and watch `show ip route ospf` on R2 lose the route
  after the dead interval (~40 s); `no shutdown` brings it back.
* Change `network 10.0.0.0 0.0.0.3 area 0` to `area 1` on one router only → the
  adjacency drops to `DOWN`/`EXSTART`, proving both ends must agree on the area.

## Result

Both routers form a **FULL** OSPF adjacency in **area 0** over 10.0.0.0/30. R1 learns
`192.168.20.0/24` as `O [110/2] via 10.0.0.2` and R2 learns `192.168.10.0/24` as
`O [110/2] via 10.0.0.1`. R1 pings PC1 (192.168.20.10) with 4/5 replies and PC0 pings
PC1 successfully, confirming dynamic routing works across the two LANs.
