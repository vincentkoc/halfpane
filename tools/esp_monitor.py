# /// script
# requires-python = ">=3.10"
# dependencies = ["pyserial", "libusb1"]
# ///
"""Restart a CH340K board and print what it sends. Usage: esp_monitor.py [SECONDS]"""

import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))

from ch340.protocol_ch340 import Serial  # noqa: E402

port = Serial("ch340://board", 115200, timeout=0.2)
port.set_lines(False, True)
time.sleep(0.1)
port.set_lines(False, False)
end = time.monotonic() + float(sys.argv[1] if len(sys.argv) > 1 else 10)
while time.monotonic() < end:
    sys.stdout.write(port.read(4096).decode("utf-8", "replace"))
    sys.stdout.flush()
port.close()
