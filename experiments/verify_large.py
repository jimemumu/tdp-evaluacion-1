"""Comprueba que cada secuencia resuelta del CSV llega a la meta en Simulator."""

import csv
import pathlib
import re
import subprocess


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build" / "ricochet.exe"
RESULTS = ROOT / "experiments" / "large_results.csv"


def main():
    with RESULTS.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    solved = {
        (row["case"], row["sequence"], row["cost"])
        for row in rows if row["status"] == "SOLVED"
    }
    for case, sequence, cost in sorted(solved):
        config = (ROOT / "configs" / case).relative_to(ROOT).as_posix()
        menu = "\n".join(("1", config, "6", sequence, "0", ""))
        result = subprocess.run(
            [str(PROGRAM)], input=menu, text=True,
            encoding="utf-8", errors="replace", cwd=str(ROOT),
            capture_output=True, timeout=30, check=False,
        )
        if result.returncode != 0 or not re.search(
            r"(?:^|\n)RESULT=SOLVED(?:\r?\n|$)", result.stdout
        ) or len(sequence.split()) != int(cost):
            raise RuntimeError("Secuencia invalida para " + case + ": " + sequence)
        print(case, "costo", cost, "simulacion SOLVED")
    print("Secuencias distintas verificadas:", len(solved))


if __name__ == "__main__":
    main()
