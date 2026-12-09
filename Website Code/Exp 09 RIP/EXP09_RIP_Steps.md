# Experiment 9 — RIP (RIPv2) Configuration

**Aim:** To configure the RIP version 2 routing protocol between two Cisco 2911 routers,
disable automatic summarisation, and verify that each router learns the remote LAN as a
RIP route and that the end hosts can communicate.

**Software:** Cisco Packet Tracer 9.0.1
**File:** `CN_EXP09_RIP.pkt`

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
| R1 | GigabitEthernet0/0 | 172.16.1.1 | 255.255.255.0 | — |
| R1 | GigabitEthernet0/1 | 172.16.0.1 | 255.255.255.252 | — |
| R2 | GigabitEthernet0/0 | 172.16.2.1 | 255.255.255.0 | — |
| R2 | GigabitEthernet0/1 | 172.16.0.2 | 255.255.255.252 | — |
| PC0 | FastEthernet0 | 172.16.1.10 | 255.255.255.0 | 172.16.1.1 |
| PC1 | FastEthernet0 | 172.16.2.10 | 255.255.255.0 | 172.16.2.1 |

---

## Step 1 — Create the file

`File → Save As …` → `CN_EXP09_RIP.pkt`.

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

## Step 4 — Configure R1 (interfaces + RIP)

Click **Router0** → **CLI**:

```
enable
configure terminal
hostname R1
interface gigabitEthernet0/0
 ip address 172.16.1.1 255.255.255.0
 no shutdown
 exit
interface gigabitEthernet0/1
 ip address 172.16.0.1 255.255.255.252
 no shutdown
 exit
router rip
 version 2
 no auto-summary
 network 172.16.0.0
 network 172.16.1.0
 exit
end
write memory
```

## Step 5 — Configure R2

Click **Router1** → **CLI**:

```
enable
configure terminal
hostname R2
interface gigabitEthernet0/0
 ip address 172.16.2.1 255.255.255.0
 no shutdown
 exit
interface gigabitEthernet0/1
 ip address 172.16.0.2 255.255.255.252
 no shutdown
 exit
router rip
 version 2
 no auto-summary
 network 172.16.0.0
 network 172.16.2.0
 exit
end
write memory
```

> **About the `network` command:** RIP is a classful protocol — the address you type is
> converted to its classful network. `172.16.x.x` is class B, so `network 172.16.0.0`
> alone already covers 172.16.0.0/16 (i.e. both the 172.16.0.0/30 link and the
> 172.16.1.0/24 LAN). Adding `network 172.16.1.0` is harmless and makes the intent
> explicit. **No wildcard mask is used with RIP**, unlike OSPF.

## Step 6 — Configure the PCs

* **PC0** → Desktop → IP Configuration → Static: `172.16.1.10` / `255.255.255.0` /
  `172.16.1.1`.
* **PC1** → Desktop → IP Configuration → Static: `172.16.2.10` / `255.255.255.0` /
  `172.16.2.1`.

## Step 7 — Verify RIP is running

On **R2**:

```
show ip protocols
```

Expected:

```
Routing Protocol is "rip"
  Sending updates every 30 seconds, next due in 0 seconds
  Invalid after 180 seconds, hold down 180, flushed after 240
  Outgoing update filter list for all interfaces is not set
  ...
  Routing for Networks:
    172.16.0.0
    172.16.2.0
  Routing Information Sources:
    Gateway         Distance      Last Update
    172.16.0.1           120      00:00:12
  Distance: (default is 120)
```

`Sending updates every 30 seconds` and `Distance: 120` confirm RIPv2 with the default
timers; `Gateway 172.16.0.1` confirms updates are being received from R1.

```
show ip route rip
```

Expected — R2 learns R1's LAN with code `R`, administrative distance 120, metric 1 hop:

```
R    172.16.1.0/24 [120/1] via 172.16.0.1, 00:00:14, GigabitEthernet0/1
```

R1 shows the mirror: `R 172.16.2.0/24 [120/1] via 172.16.0.2`.

> **If the route is missing**, wait 30–60 s (RIP sends full updates every 30 s) and
> re-run `show ip route rip`. Also make sure both routers use `version 2` — a v1/v2
> mismatch means no updates are accepted.

## Step 8 — Verify end-to-end connectivity

On **R2**:

```
ping 172.16.1.1
```

Expected: `!!!!!` (5/5, or 4/5 the very first time while ARP resolves).

On **R1**:

```
ping 172.16.2.10
```

Expected: 4/5 replies.

From **PC0** → Desktop → Command Prompt:

```
ping 172.16.2.10
```

Expected: replies with TTL 127 (two router hops).

## Step 9 — Observe the effect of `no auto-summary`

1. On **R2**: `configure terminal` → `router rip` → `auto-summary` → `end`.
2. On **R1**: `clear ip route *` then `show ip route rip`.
3. R1 now receives **172.16.0.0/16** (the classful summary) instead of
   `172.16.2.0/24`, which is less precise and can black-hole traffic in a discontiguous
   network.
4. Restore it with `no auto-summary` on both routers.

This is why `no auto-summary` is configured with RIPv2 in modern networks.

## Result

Both routers run **RIPv2** with automatic summarisation **disabled**. R2 learns
`172.16.1.0/24` as `R [120/1] via 172.16.0.1` and R1 learns `172.16.2.0/24` as
`R [120/1] via 172.16.0.2`. R2 pings R1's LAN interface 5/5, R1 pings PC1 4/5, and
PC0 reaches PC1 — RIP convergence and end-to-end routing are verified.
