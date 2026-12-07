# Mini SDN Controller

A C++ SDN controller that installs flow rules on an Open vSwitch switch
through a Python switch agent, tested in Mininet.

## Architecture (Sprint 1 proof of concept)

- `controller/` - C++17 controller. Connects to the agent over TCP and
  sends line-based commands (`HELLO`, `ADD_FLOW <spec>`).
- `agent/` - Python agent, one per Mininet network. Listens on
  127.0.0.1:9000, replies `ACK` / `OK` / `ERR ...`, applies rules with
  `ovs-ofctl`.
- `topology/` - Mininet script: 2 hosts, 1 switch, `fail-mode=secure`
  (the switch drops all traffic until a rule is installed).

The controller connects out to the agent, since the agent is the listener.

## Requirements

Ubuntu 24.04 (WSL2 works): `build-essential cmake git mininet
openvswitch-switch python3-pip net-tools iperf netcat-openbsd`

```bash
sudo service openvswitch-switch start
```

## Build

```bash
cmake -S controller -B controller/build
cmake --build controller/build
```

## Run the proof of concept (3 terminals, from the repo root)

1. Terminal A: `sudo python3 topology/two_hosts.py`
2. Terminal B: `sudo python3 agent/agent.py`
3. In terminal A at `mininet>`: `h1 ping -c 2 h2` (expected: 100% loss)
4. Terminal C: `./controller/build/controller`
   (expected: `handshake OK`, two `OK` replies, `all flows installed`)
5. In terminal A: `h1 ping -c 2 h2` (expected: 0% loss), then
   `sh ovs-ofctl dump-flows s1` (expected: two flow entries)
6. Cleanup: `exit`, then `sudo mn -c`

## Protocol

| Request | Reply |
|---|---|
| `HELLO` | `ACK` |
| `ADD_FLOW <ovs flow spec>` | `OK` or `ERR <reason>` |
