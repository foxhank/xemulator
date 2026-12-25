#!/usr/bin/env python3
"""Send HMP commands through the guest's QMP socket.
usage: qmp-helper.py CMD [CMD...]   e.g. qmp-helper.py "screendump frame.ppm" "savevm cp-done"
"""
import json, socket, sys, time

s = socket.socket(socket.AF_UNIX); s.settimeout(600); s.connect("qmp")
f = s.makefile("rwb", buffering=0); f.readline()
f.write(b'{"execute":"qmp_capabilities"}\n'); json.loads(f.readline())
for c in sys.argv[1:]:
    f.write((json.dumps({"execute": "human-monitor-command", "arguments": {"command-line": c}}) + "\n").encode())
    time.sleep(1)
    print(c, "=>", json.loads(f.readline()).get("return", ""))
