# Experiment 2(a) — Wired and Wireless LAN using Hub, Switch and Access Point

**Aim:** To build a local area network with a hub segment, a switch segment and a wireless
segment, assign IP addresses from one subnet, and verify connectivity between a wired
host and a wireless host.

**Software:** Cisco Packet Tracer 9.0.1
**File:** `CN_EXP02a_Wired_Wireless_LAN.pkt`

---

## Devices required

| Qty | Device | Palette path | Model shown |
|---|---|---|---|
| 1 | Hub | Hubs | `Hub-PT` |
| 1 | Switch | Switches | `2960-24TT` (palette entry `2960 IOS15`) |
| 1 | Access Point | Wireless Devices | `AccessPoint-PT` |
| 4 | PC | End Devices | `PC-PT` |
| 1 | Laptop | End Devices | `Laptop-PT` |

Addressing plan — one subnet, **192.168.0.0/24**, no gateway (all hosts are local):

| Device | Interface | IP address | Mask |
|---|---|---|---|
| PC0 | FastEthernet0 | 192.168.0.11 | 255.255.255.0 |
| PC1 | FastEthernet0 | 192.168.0.12 | 255.255.255.0 |
| PC2 | FastEthernet0 | 192.168.0.13 | 255.255.255.0 |
| PC3 | FastEthernet0 | 192.168.0.14 | 255.255.255.0 |
| Laptop0 | Wireless0 | 192.168.0.15 | 255.255.255.0 |

---

## Step 1 — Create the file

1. Open Cisco Packet Tracer.
2. `File → Save As …`
3. Save as `CN_EXP02a_Wired_Wireless_LAN.pkt` in the lab folder.

## Step 2 — Place the devices

Click the device type in the bottom-left palette, click the model in the right-hand list,
then click on the workspace. Lay them out left to right:

| Device | Approx. position (workspace X, Y) |
|---|---|
| Hub0 | 180, 180 |
| PC0 | 110, 350 |
| PC1 | 250, 350 |
| Switch0 | 560, 180 |
| PC2 | 500, 350 |
| PC3 | 640, 350 |
| Access Point0 | 900, 180 |
| Laptop0 | 900, 350 |

> Packet Tracer names the access point **`Access Point0`** (with a space) — remember this
> when you cable it.

## Step 3 — Cable the topology

Use **Connections → Copper Straight-Through** for every link
(`Add Link` dialog → Media Type, Origination Device/Port, Destination Device/Port).

| # | From | Port | To | Port |
|---|---|---|---|---|
| 1 | PC0 | FastEthernet0 | Hub0 | FastEthernet0 |
| 2 | PC1 | FastEthernet0 | Hub0 | FastEthernet1 |
| 3 | Hub0 | FastEthernet2 | Switch0 | FastEthernet0/1 |
| 4 | PC2 | FastEthernet0 | Switch0 | FastEthernet0/2 |
| 5 | PC3 | FastEthernet0 | Switch0 | FastEthernet0/3 |
| 6 | Switch0 | FastEthernet0/4 | Access Point0 | Port 0 |

> The Hub-PT ports are named `FastEthernet0`, `FastEthernet1`, … (not `Port 1`).
> Wait for the link dots to turn **green** (switch ports take ~30 s while STP converges).

## Step 4 — Fit the wireless NIC in the laptop

A default `Laptop-PT` has a wired Ethernet module, so it has no wireless interface yet.

1. Click **Laptop0** to open its window.
2. Go to the **Physical** tab.
3. Click the **power button** on the laptop to switch it **off**.
4. In the **MODULES** list (left/bottom), select **`WPC300N`** and drag it onto the empty
   module slot of the laptop. It replaces the wired module.
5. Click the **power button** again to switch the laptop **on**.
6. Open the **Config** tab — the interface list must now show **`Wireless0`** instead of
   `FastEthernet0`.

## Step 5 — Configure the access point

1. Click **Access Point0** → **Config** tab.
2. Leave the defaults: **SSID = `Default`**, **Authentication = Disabled**, 2.4 GHz band,
   Port Status **On**. (If you change the SSID, every wireless client must match it.)

## Step 6 — Assign IP addresses to the PCs

For each of PC0 … PC3:

1. Click the PC → **Desktop** tab → **IP Configuration**.
2. Select **Static**.
3. Enter the IPv4 address, `255.255.255.0` as subnet mask, and leave Default Gateway
   as `0.0.0.0`.
4. Press **Tab** after each field so the value is committed (the mask is pre-filled —
   select the whole field before typing or you will get `255.255.2255.255.255.055.0`).

| PC | IP address | Subnet mask | Gateway |
|---|---|---|---|
| PC0 | 192.168.0.11 | 255.255.255.0 | 0.0.0.0 |
| PC1 | 192.168.0.12 | 255.255.255.0 | 0.0.0.0 |
| PC2 | 192.168.0.13 | 255.255.255.0 | 0.0.0.0 |
| PC3 | 192.168.0.14 | 255.255.255.0 | 0.0.0.0 |

## Step 7 — Assign the laptop's wireless IP

1. Click **Laptop0** → **Config** tab.
2. In the left tree click **`Wireless0`**.
3. Confirm **SSID = `Default`**, **Port Status = On**, **Authentication = Disabled**.
4. Under **IP Configuration** select **Static**.
5. Set **IPv4 Address = `192.168.0.15`**, **Subnet Mask = `255.255.255.0`**.

## Step 8 — Verify connectivity

1. Click **Laptop0** → **Desktop** tab → **Command Prompt**.
2. Run:

```
ping 192.168.0.11
```

Expected:

```
Reply from 192.168.0.11: bytes=32 time=23ms TTL=128
Reply from 192.168.0.11: bytes=32 time=22ms TTL=128
Reply from 192.168.0.11: bytes=32 time=10ms TTL=128
Reply from 192.168.0.11: bytes=32 time=15ms TTL=128

Packets: Sent = 4, Received = 4, Lost = 0 (0% loss)
```

3. Repeat from **PC0**'s command prompt for the other hosts, e.g. `ping 192.168.0.15`
   (wireless), `ping 192.168.0.13` (switch segment), `ping 192.168.0.12` (same hub).
4. Open the laptop's **Desktop → PC Wireless → Connect** tab to show the AP association
   (Signal strength / Link Status).

## Step 9 — Observe the behaviour

Switch to **Simulation** mode, add a **PDU** from PC0 to PC1, and step through it:

* **Hub segment** — the hub copies the frame out of *every* other port, so PC1's frame is
  also seen by any other host on the hub (one collision domain for the whole hub).
* **Switch segment** — the switch forwards the frame only out of the port where the
  destination MAC was learned (one collision domain per port).
* **Wireless segment** — the AP bridges the 802.11 frame from Laptop0 onto the wired
  LAN, so the laptop behaves like any other host in 192.168.0.0/24.

## Result

The wired hub segment, the switched segment and the wireless segment all operate in the
single subnet 192.168.0.0/24. Laptop0 (192.168.0.15, wireless) successfully pings
PC0 (192.168.0.11, hub segment) with **4/4 replies, 0% loss**, proving end-to-end
connectivity across hub → switch → access point.

---

### Notes / troubleshooting

* Link dot stays **red** → wrong cable type or wrong port; use Copper Straight-Through
  for PC↔switch/hub/AP and check the port names.
* Laptop cannot ping → check `Wireless0` exists (module fitted), SSID matches the AP, and
  the IP is static, not DHCP.
* `%` in `ping` is not a comment in Packet Tracer; type the command plainly.
