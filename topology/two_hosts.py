#!/usr/bin/env python3
"""2 hosts + 1 OVS switch, no controller, fail-mode secure."""
from mininet.net import Mininet
from mininet.node import OVSSwitch
from mininet.cli import CLI
from mininet.log import setLogLevel


def run():
    net = Mininet(controller=None, switch=OVSSwitch, autoSetMacs=True)
    h1 = net.addHost("h1", ip="10.0.0.1/24")
    h2 = net.addHost("h2", ip="10.0.0.2/24")
    s1 = net.addSwitch("s1", failMode="secure")
    net.addLink(h1, s1)
    net.addLink(h2, s1)
    net.start()
    CLI(net)
    net.stop()


if __name__ == "__main__":
    setLogLevel("info")
    run()
