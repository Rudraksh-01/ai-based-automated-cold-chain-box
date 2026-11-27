"""Plot a log.csv from log_serial.py: temperature vs. the 2-8 C safe band,
and report the share of time spent inside the safe range.

Usage:
    python plot_log.py log.csv
"""
import sys

import matplotlib.pyplot as plt
import pandas as pd

SAFE_MIN, SAFE_MAX = 2.0, 8.0


def main():
    if len(sys.argv) != 2:
        print("Usage: python plot_log.py log.csv")
        sys.exit(1)

    df = pd.read_csv(sys.argv[1])
    df["timestamp"] = pd.to_datetime(df["timestamp"])
    df = df.dropna(subset=["temp_C"])

    in_range = df["temp_C"].between(SAFE_MIN, SAFE_MAX).mean() * 100
    print(f"Samples: {len(df)}")
    print(f"Min / Max / Mean temperature: {df['temp_C'].min():.2f} / {df['temp_C'].max():.2f} / {df['temp_C'].mean():.2f} C")
    print(f"Time inside {SAFE_MIN}-{SAFE_MAX} C: {in_range:.1f}%")

    fig, ax = plt.subplots(figsize=(10, 4))
    ax.axhspan(SAFE_MIN, SAFE_MAX, alpha=0.15, label="Safe range 2-8 C")
    ax.plot(df["timestamp"], df["temp_C"], label="Temperature")
    ax.set_xlabel("Time")
    ax.set_ylabel("Temperature (C)")
    ax.set_title("Cold chain box temperature")
    ax.legend()
    fig.autofmt_xdate()
    fig.tight_layout()
    fig.savefig("temperature_plot.png", dpi=150)
    print("Saved temperature_plot.png")


if __name__ == "__main__":
    main()
