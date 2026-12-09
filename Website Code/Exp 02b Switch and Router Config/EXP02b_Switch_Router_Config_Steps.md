# Experiment 2(b) — Switch and Router Configuration (VLAN + Router Interface)

**Aim:** To configure a Cisco 2960 switch with a named VLAN and assign ports to it, and to
configure a Cisco 2911 router interface so that the PCs on the switch can reach the router
gateway.

**Software:** Cisco Packet Tracer 9.0.1
**File:** `CN_EXP02b_Switch_Router_Config.pkt`

---

## Devices required

| Qty | Device | Palette path | Model shown |
|---|---|---|---|
| 1 | Switch | Switches | `2960-24TT` (palette entry `2960 IOS15`) |
| 1 | Router | Routers | `2911` |
| 3 | PC | End Devices | `PC-PT` |

Addressing plan — **192.168.10.0/24**, gateway 192.168.10.1:

| Device | Interface | IP address | Mask | Gateway |
|---|---|---|---|---|
| PC0 | FastEthernet0 | 192.168.10.11 | 255.255.255.0 | 192.168.10.1 |
| PC1 | FastEthernet0 | 192.168.10.12 | 255.255.255.0 | 192.168.10.1 |
| PC2 | FastEthernet0 | 192.168.10.13 | 255.255.255.0 | 192.168.10.1 |
| Router0 (R1) | GigabitEthernet0/0 | 192.168.10.1 | 255.255.255.0 | — |

VLAN plan:

| VLAN | Name | Ports |
|---|---|---|
| 10 | SALES | Fa0/1, Fa0/2, Fa0/3, Fa0/4 |

---

## Step 1 — Create the file

1. Open Cisco Packet Tracer → `File → Save As …`
2. Save as `CN_EXP02b_Switch_Router_Config.pkt`.

## Step 2 — Place the devices

| Device | Approx. position (workspace X, Y) |
|---|---|
| Switch0 | 180, 240 |
| Router0 | 560, 240 |
| PC0 | 120, 420 |
| PC1 | 320, 420 |
| PC2 | 520, 420 |

## Step 3 — Cable the topology

**Connections → Copper Straight-Through** for all four links (the router's G0/0 is a
10/100/1000 port, so a straight-through cable is correct here).

| # | From | Port | To | Port |
|---|---|---|---|---|
| 1 | PC0 | FastEthernet0 | Switch0 | FastEthernet0/1 |
| 2 | PC1 | FastEthernet0 | Switch0 | FastEthernet0/2 |
| 3 | PC2 | FastEthernet0 | Switch0 | FastEthernet0/3 |
| 4 | Switch0 | FastEthernet0/4 | Router0 | GigabitEthernet0/0 |

> All four switch ports are put into VLAN 10, so the router port can be any of
> Fa0/1–Fa0/4. Wait for the link dots to go **green**.

## Step 4 — Assign IP addresses to the PCs

For PC0, PC1 and PC2: click the PC → **Desktop → IP Configuration** → **Static**, then
enter the address, mask `255.255.255.0` and gateway `192.168.10.1`. Press **Tab** after
each field to commit it.

## Step 5 — Configure the switch

Click **Switch0** → **CLI** tab → press `Enter` → type:

```
enable
configure terminal
hostname S1
vlan 10
 name SALES
 exit
interface range fastEthernet0/1 - 4
 switchport mode access
 switchport access vlan 10
 exit
end
write memory
```

Then verify:

```
show vlan brief
```

Expected — VLAN 10 exists and owns the four ports:

```
VLAN Name                             Status    Ports
---- -------------------------------- --------- -------------------------------
1    default                          active    Fa0/5, Fa0/6, ... Fa0/24
                                                Gig0/1, Gig0/2
10   SALES                            active    Fa0/1, Fa0/2, Fa0/3, Fa0/4
```

```
show interfaces status
```

Expected — Fa0/1–Fa0/4 show `connected`, `Vlan 10`:

```
Port      Name        Status       Vlan    Duplex  Speed Type
Fa0/1                 connected    10      a-full  a-100 10/100BaseTX
Fa0/2                 connected    10      a-full  a-100 10/100BaseTX
Fa0/3                 connected    10      a-full  a-100 10/100BaseTX
Fa0/4                 connected    10      a-full  a-100 10/100BaseTX
```

> `show vlan brief` prints a `--More--` prompt; press **Space** to continue.

## Step 6 — Configure the router

Click **Router0** → **CLI** tab → `Enter` → type:

```
enable
configure terminal
hostname R1
interface gigabitEthernet0/0
 ip address 192.168.10.1 255.255.255.0
 no shutdown
 exit
end
write memory
```

Verify:

```
show ip interface brief
```

Expected:

```
Interface              IP-Address      OK? Method Status                Protocol
GigabitEthernet0/0     192.168.10.1    YES manual up                    up
GigabitEthernet0/1     unassigned      YES unset  administratively down down
```

`up/up` proves the switch port is forwarding the router's traffic.

## Step 7 — Verify end-to-end connectivity

From the router's CLI:

```
ping 192.168.10.11
ping 192.168.10.12
ping 192.168.10.13
```

Expected: `!!!!!` (4 or 5 of 5). The **first** packet is normally lost because the router
has to ARP for the PC's MAC address — repeat the ping and it will be 5/5.

From PC0's **Desktop → Command Prompt**:

```
ping 192.168.10.12
ping 192.168.10.1
```

Both must succeed: PC↔PC traffic is switched inside VLAN 10, PC↔router traffic goes out
the access port on Fa0/4 (untagged, so no sub-interface is needed).

## Step 8 — Observe

* `show mac address-table` on S1 lists the PCs' MACs on Fa0/1–Fa0/3 — the switch has
  learned them by source address.
* Because every port is in the **same** VLAN, all three PCs are in one broadcast domain.
  Putting PC2 in a *different* VLAN would cut it off from PC0/PC1 until inter-VLAN routing
  (`interface g0/0.10` / `g0/0.20` sub-interfaces + a trunk) is configured. This is the
  natural extension of the experiment.

## Result

Switch **S1** has VLAN **10 (SALES)** active on Fa0/1–Fa0/4, and router **R1** has
GigabitEthernet0/0 configured as **192.168.10.1/24** in the up/up state. R1 successfully
pings PC0, PC1 and PC2 (4/5 on the first run, 5/5 afterwards), and the PCs reach the
gateway and each other.
