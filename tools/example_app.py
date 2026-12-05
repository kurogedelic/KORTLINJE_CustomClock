#!/usr/bin/env python3
"""Example script for the clock API (docs/API.md). Standard library only.

    KORTLINJE_KEY=<api key> python3 tools/example_app.py [http://kortlinje-c3.local]

Draws a bar moving across app slot 1 and prints events (key presses, mode changes).
"""
import json, os, sys, time, urllib.parse, urllib.request

CLOCK = sys.argv[1] if len(sys.argv) > 1 else "http://kortlinje-c3.local"
KEY = os.environ["KORTLINJE_KEY"]
W, H = 42, 9


def call(path, fields=None):
    data = urllib.parse.urlencode(fields).encode() if fields is not None else None
    req = urllib.request.Request(CLOCK + path, data=data, headers={"X-Api-Key": KEY})
    with urllib.request.urlopen(req, timeout=5) as r:
        return json.load(r)


def bits(on):
    return "".join("1" if on(x, y) else "0" for y in range(H) for x in range(W))


seen = call("/api/v1/events")["seq"]
x = 0
first = True
while True:
    fields = {"slot": 1, "bits": bits(lambda px, py: abs(px - x) < 3 and 1 <= py <= 7)}
    if first:
        fields["show"] = 1
        first = False
    call("/api/v1/slot", fields)
    x = (x + 1) % W
    events = call(f"/api/v1/events?since={seen}")
    for e in events["events"]:
        print(e["type"], e["value"])
    seen = events["seq"]
    time.sleep(0.2)
