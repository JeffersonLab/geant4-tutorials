#!/usr/bin/env python3
"""Plot Geant4 CSV H1/H2 histograms, excluding underflow and overflow bins."""

import argparse
import csv
import math
from pathlib import Path


def read_histogram(filename):
    lines = Path(filename).read_text().splitlines()
    axes = []
    title = Path(filename).stem
    for line in lines:
        if line.startswith("#title "):
            title = line[7:]
        if line.startswith("#axis fixed "):
            _, _, bins, low, high = line.split()
            axes.append((int(bins), float(low), float(high)))
    if len(axes) not in (1, 2):
        raise ValueError(f"{filename}: expected a fixed-bin H1 or H2 histogram")
    data = list(csv.DictReader(line for line in lines if line and not line.startswith("#")))
    expected = math.prod(axis[0] + 2 for axis in axes)
    if len(data) != expected:
        raise ValueError(f"{filename}: expected {expected} bins including underflow/overflow")
    weights = [float(row["Sw"]) for row in data]
    edges = [[low + i * (high - low) / bins for i in range(bins + 1)]
             for bins, low, high in axes]
    if len(axes) == 1:
        values = weights[1:-1]
    else:
        nx, ny = axes[0][0], axes[1][0]
        # Geant4 stores the x bin as the fastest-varying index.
        values = [weights[y * (nx + 2) + 1:y * (nx + 2) + nx + 1] for y in range(1, ny + 1)]
    return title, edges, values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", help="Geant4 H1/H2 CSV files; shell globs are accepted")
    parser.add_argument("-o", "--output", help="save a figure instead of opening a window")
    args = parser.parse_args()
    import matplotlib
    if args.output:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    columns = min(2, len(args.files))
    rows = (len(args.files) + columns - 1) // columns
    figure, axes = plt.subplots(rows, columns, squeeze=False, figsize=(6 * columns, 4 * rows))
    for axis, filename in zip(axes.flat, args.files):
        title, edges, values = read_histogram(filename)
        if len(edges) == 1:
            axis.stairs(values, edges[0])
            axis.set_xlabel("Drift-chamber hits per event")
            axis.set_ylabel("Events (sum of weights)")
        else:
            mesh = axis.pcolormesh(edges[0], edges[1], values, shading="flat")
            axis.set_xlabel("Local x [mm]")
            axis.set_ylabel("Local y [mm]")
            figure.colorbar(mesh, ax=axis, label="Hits (sum of weights)")
        axis.set_title(title)
    for axis in list(axes.flat)[len(args.files):]:
        axis.set_visible(False)
    figure.tight_layout()
    if args.output:
        figure.savefig(args.output, dpi=150)
    else:
        plt.show()


if __name__ == "__main__":
    main()
