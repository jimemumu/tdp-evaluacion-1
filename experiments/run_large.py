"""Repite las mediciones LARGE usando el menu del programa, sin paquetes extra."""

import argparse
import csv
import pathlib
import re
import subprocess
import time


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROGRAM = ROOT / "build" / "ricochet.exe"
CASES = (
    "LargeTwoRobotsBenchmark.cfg",
    "LargeBenchmark.cfg",
    "LargeBarrierBenchmark.cfg",
    "LargeGateBenchmark.cfg",
    "Large1024Benchmark.cfg",
)
HEURISTICS = ("ZERO", "ORDEN", "RAY", "CUSTOM")
FIELDS = (
    "case", "repeat", "heuristic", "policy", "safety_seconds",
    "status", "cost", "solver_seconds", "wall_seconds",
    "generated", "expanded", "sequence",
)


def field(output, name):
    match = re.search(r"(?:^|\s)" + name + r"=([^\r\n]*)", output)
    if match is None:
        raise RuntimeError("Falta " + name + " en la salida del programa")
    return match.group(1).strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("--safety", type=int, default=10)
    parser.add_argument("--case", choices=CASES)
    parser.add_argument("--append", action="store_true")
    args = parser.parse_args()
    if args.runs < 1 or args.safety < 1:
        parser.error("runs y safety deben ser positivos")
    if not PROGRAM.is_file():
        parser.error("Primero ejecute mingw32-make")

    input_dir = ROOT / "build" / "benchmark_inputs"
    input_dir.mkdir(parents=True, exist_ok=True)
    output_path = ROOT / "experiments" / "large_results.csv"
    selected_cases = (args.case,) if args.case else CASES

    for name in selected_cases:
        content = (ROOT / "configs" / name).read_text(encoding="utf-8")
        content, count = re.subn(
            r"(?m)^SAFETY_TIME_SECONDS=\d+$",
            "SAFETY_TIME_SECONDS=" + str(args.safety),
            content,
        )
        if count != 1:
            raise RuntimeError("Limite de tiempo invalido en " + name)
        (input_dir / name).write_text(content, encoding="utf-8")

    add_header = not args.append or not output_path.exists()
    mode = "a" if args.append else "w"
    with output_path.open(mode, newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDS)
        if add_header:
            writer.writeheader()
        for repeat in range(1, args.runs + 1):
            for name in selected_cases:
                order = HEURISTICS[repeat - 1:] + HEURISTICS[:repeat - 1]
                for heuristic in order:
                    config_path = input_dir / name
                    relative_path = config_path.relative_to(ROOT).as_posix()
                    menu = "\n".join((
                        "1", relative_path, "3", heuristic, "COST", "4", "0", ""
                    ))
                    began = time.perf_counter()
                    result = subprocess.run(
                        [str(PROGRAM)], input=menu, text=True,
                        encoding="utf-8", errors="replace", cwd=str(ROOT),
                        capture_output=True, timeout=args.safety + 15,
                        check=False,
                    )
                    wall_seconds = time.perf_counter() - began
                    if result.returncode != 0:
                        raise RuntimeError(
                            "El programa termino con codigo " +
                            str(result.returncode) + " en " + name + "/" +
                            heuristic + "\n" + result.stderr
                        )
                    row = {
                        "case": name,
                        "repeat": repeat,
                        "heuristic": heuristic,
                        "policy": "COST",
                        "safety_seconds": args.safety,
                        "status": field(result.stdout, "RESULT"),
                        "cost": field(result.stdout, "COST"),
                        "solver_seconds": field(result.stdout, "TIME_SECONDS"),
                        "wall_seconds": "%.6f" % wall_seconds,
                        "generated": field(result.stdout, "GENERATED"),
                        "expanded": field(result.stdout, "EXPANDED"),
                        "sequence": field(result.stdout, "SOLUTION"),
                    }
                    writer.writerow(row)
                    stream.flush()
                    print(
                        name, "run", repeat, heuristic, row["status"],
                        row["solver_seconds"], "s; expanded", row["expanded"],
                        flush=True,
                    )


if __name__ == "__main__":
    main()
