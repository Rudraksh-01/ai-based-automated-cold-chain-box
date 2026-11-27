"""Save the box's serial output to a CSV file with real timestamps.

Usage:
    python log_serial.py --port COM3 --out log.csv
Press Ctrl+C to stop.
"""
import argparse
import csv
import datetime as dt

import serial


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", required=True, help="e.g. COM3 or /dev/ttyACM0")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--out", default="log.csv")
    args = ap.parse_args()

    header = ["timestamp", "ms", "temp_C", "humidity_pct", "slope_C_per_min", "cooler", "fan", "alarm"]
    with serial.Serial(args.port, args.baud, timeout=2) as ser, open(args.out, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(header)
        print(f"Logging to {args.out} (Ctrl+C to stop)")
        try:
            while True:
                line = ser.readline().decode(errors="ignore").strip()
                parts = line.split(",")
                # data lines start with a number (millis); skip the header and error lines
                if len(parts) == 7 and parts[0].isdigit():
                    writer.writerow([dt.datetime.now().isoformat(timespec="seconds")] + parts)
                    f.flush()
                    print(line)
        except KeyboardInterrupt:
            print("\nStopped.")


if __name__ == "__main__":
    main()
