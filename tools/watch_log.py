"""Records the sensor's readings to build/<label>.csv.

Usage: python tools/watch_log.py <port> <minutes> <label>
Example: python tools/watch_log.py COM4 30 still-at-mirror

Recordings show when a room is in use, so they stay on this PC: git ignores build/ and *.csv.
"""
import csv
import json
import pathlib
import re
import sys
import time

COLUMNS = ["ms", "room", "close", "moving_cm", "moving_energy", "still_cm", "still_energy"]


def row(line):
    """The values of one `watch` line, or None for any other line."""
    try:
        reading = json.loads(line).get("watch")
    except (ValueError, AttributeError):
        return None
    if not isinstance(reading, dict):
        return None
    return [int(reading.get(column, 0)) for column in COLUMNS]


def main():
    if len(sys.argv) != 4 or not re.fullmatch(r"[\w-]+", sys.argv[3]):
        sys.exit(__doc__)
    import serial  # pyserial

    port, minutes, label = sys.argv[1], float(sys.argv[2]), sys.argv[3]
    path = pathlib.Path(__file__).resolve().parent.parent / "build" / f"{label}.csv"
    if path.exists():
        sys.exit(f"{path} already exists. Choose another label.")
    path.parent.mkdir(exist_ok=True)

    count = 0
    with serial.Serial(port, 115200, timeout=1) as unit, open(path, "w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow(COLUMNS)
        unit.write(b"watch on\n")
        end = time.monotonic() + minutes * 60
        try:
            while time.monotonic() < end:
                values = row(unit.readline().decode("utf-8", "replace"))
                if values:
                    writer.writerow(values)
                    count += 1
        except KeyboardInterrupt:
            pass
        unit.write(b"watch off\n")
    print(f"{count} readings in {path}")
    if not count:
        sys.exit("No readings. Check the port, and send `status` to see the faults.")


if __name__ == "__main__":
    main()
