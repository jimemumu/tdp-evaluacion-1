"""Mide CUSTOM y verifica cada solucion con Simulator y un modelo independiente."""
import argparse
import csv
import pathlib
import re
import subprocess
import time

from run_large import field

ROOT = pathlib.Path(__file__).resolve().parents[1]
PROGRAM = ROOT / 'build' / 'ricochet.exe'


def verify_independently(content, sequence):
    lines = content.splitlines()
    meta = dict(line.split('=', 1) for line in lines[1:lines.index('[BOARD]')] if '=' in line)
    width, height = int(meta['WIDTH']), int(meta['HEIGHT'])
    start = lines.index('[BOARD]') + 1
    board = ''.join(lines[start:start + height])
    symbols = '@' + ''.join(symbol for symbol in '123456789' if symbol in board)
    positions = {symbol: board.index(symbol) for symbol in symbols}
    terrain = ''.join('.' if cell in symbols else cell for cell in board)
    friction = dict(line.split('=') for line in lines[lines.index('[FRICTION]') + 1:] if line)
    opened, pending = 0, 0
    directions = {'U': (-1, 0), 'D': (1, 0), 'L': (0, -1), 'R': (0, 1)}
    for token in sequence.split():
        assert len(token) == 2 and token[0] in positions and token[1] in directions, token
        robot, direction = token
        old = positions[robot]
        row, col = divmod(old, width)
        dr, dc = directions[direction]
        momentum = int(meta['INITIAL_MOMENTUM'])
        while True:
            nr, nc = row + dr, col + dc
            if not (0 <= nr < height and 0 <= nc < width):
                break
            cell = nr * width + nc
            tile = terrain[cell]
            if tile == '#' or cell in positions.values():
                break
            if 'A' <= tile <= 'Z' and not opened & (1 << (ord(tile) - 65)):
                break
            row, col = nr, nc
            momentum = max(0, momentum - int(friction[robot]))
            if momentum == 0:
                break
        destination = row * width + col
        assert destination != old, token
        positions[robot] = destination
        tile = terrain[destination]
        if 'a' <= tile <= 'z':
            bit = 1 << (ord(tile) - 97)
            if pending & bit:
                opened ^= bit
            pending ^= bit
    assert positions['@'] == terrain.index('*'), 'La cadena no llega a la meta'


def rotate(content, turns):
    lines = content.splitlines()
    begin = lines.index('[BOARD]') + 1
    board = lines[begin:begin + 44]
    for unused in range(turns):
        board = [''.join(row) for row in zip(*board[::-1])]
    lines[begin:begin + 44] = board
    lines[1] = 'NAME=generated_large_01_rot' + str(turns * 90)
    return ('\n'.join(lines) + '\n').replace('SAFETY_TIME_SECONDS=2000', 'SAFETY_TIME_SECONDS=30')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--runs', type=int, default=3)
    parser.add_argument('--rotations', action='store_true')
    args = parser.parse_args()
    if args.runs < 1:
        parser.error('runs debe ser positivo')
    content = (ROOT / 'configs' / 'GeneratedLarge01.cfg').read_text(encoding='utf-8')
    variants = [('original', repeat, content) for repeat in range(1, args.runs + 1)]
    if args.rotations:
        variants += [('rot' + str(turns * 90), 1, rotate(content, turns)) for turns in (1, 2, 3)]
    inputs = ROOT / 'build' / 'generated_inputs'
    inputs.mkdir(exist_ok=True)
    names = ('variant', 'repeat', 'heuristic', 'policy', 'safety_seconds', 'pool_limit',
             'status', 'cost', 'solver_seconds', 'wall_seconds', 'generated', 'expanded',
             'independent_goal', 'simulator_goal', 'sequence')
    with (ROOT / 'experiments' / 'generated_results.csv').open('w', encoding='utf-8', newline='') as stream:
        writer = csv.DictWriter(stream, fieldnames=names)
        writer.writeheader()
        for variant, repeat, config in variants:
            path = inputs / (variant + '.cfg')
            path.write_text(config, encoding='utf-8')
            menu = '\n'.join(('1', path.relative_to(ROOT).as_posix(), '4', '5', '0', ''))
            began = time.perf_counter()
            run = subprocess.run([str(PROGRAM)], input=menu, text=True, capture_output=True,
                                 cwd=ROOT, timeout=2100)
            wall = time.perf_counter() - began
            assert run.returncode == 0, run.stderr
            sequence = field(run.stdout, 'SOLUTION')
            status = field(run.stdout, 'RESULT')
            assert status in ('SOLVED', 'TIME_LIMIT', 'MEMORY_LIMIT'), run.stdout
            solved = status == 'SOLVED'
            if solved:
                assert len(re.findall(r'\bRESULT=SOLVED', run.stdout)) == 2
                assert len(sequence.split()) == int(field(run.stdout, 'COST'))
                verify_independently(config, sequence)
            if variant == 'original':
                assert solved, run.stdout
            row = dict(variant=variant, repeat=repeat, heuristic='CUSTOM', policy='COST',
                       safety_seconds=2000 if variant == 'original' else 30,
                       pool_limit=2500000, status=status,
                       cost=field(run.stdout, 'COST'), solver_seconds=field(run.stdout, 'TIME_SECONDS'),
                       wall_seconds=f'{wall:.6f}', generated=field(run.stdout, 'GENERATED'),
                       expanded=field(run.stdout, 'EXPANDED'), independent_goal=int(solved),
                       simulator_goal=int(solved), sequence=sequence)
            writer.writerow(row)
            stream.flush()
            if variant == 'original' and repeat == 1:
                (ROOT / 'experiments' / 'generated_solution.txt').write_text(run.stdout, encoding='utf-8')
            print(variant, repeat, status, row['cost'], row['solver_seconds'], 's', flush=True)


if __name__ == '__main__':
    main()
