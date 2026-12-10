#!/usr/bin/env python3
"""Merge Geant4 CSV worker ntuples from one run, preserving a single metadata header."""

import argparse
import csv
from pathlib import Path


def read_ntuple(filename):
    lines = Path(filename).read_text().splitlines()
    header = [line for line in lines if line.startswith("#")]
    schema = [line for line in header if line.startswith("#column ")]
    if not schema:
        raise ValueError(f"{filename}: no Geant4 ntuple column metadata")
    rows = list(csv.reader(line for line in lines if line and not line.startswith("#")))
    if any(len(row) != len(schema) for row in rows):
        raise ValueError(f"{filename}: row width differs from the declared schema")
    return header, schema, rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+")
    parser.add_argument("-o", "--output", required=True)
    args = parser.parse_args()
    if Path(args.output).resolve() in {Path(p).resolve() for p in args.files}:
        parser.error("the output must differ from every input")
    header, schema, rows = read_ntuple(args.files[0])
    for filename in args.files[1:]:
        _, other_schema, other_rows = read_ntuple(filename)
        if other_schema != schema:
            parser.error(f"{filename}: schema differs from the first input")
        rows.extend(other_rows)
    names = [line.split()[-1] for line in schema]
    if "EventID" in names:
        index = names.index("EventID")
        ids = [int(row[index]) for row in rows]
        if len(ids) != len(set(ids)):
            parser.error("duplicate event IDs: select worker files from a single run")
        rows.sort(key=lambda row: int(row[index]))
    with open(args.output, "w", newline="") as stream:
        stream.write("\n".join(header) + "\n")
        csv.writer(stream).writerows(rows)
    print(f"Merged {len(rows)} rows from {len(args.files)} worker files into {args.output}")


if __name__ == "__main__":
    main()
