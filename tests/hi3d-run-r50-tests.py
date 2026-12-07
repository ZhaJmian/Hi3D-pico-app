"""Build and run the R50 handoff suite on a desktop with Python 3 and a C++17 compiler."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
sdk = root / 'OpenXR_Native_SDK'
samples = sdk / 'Samples'
demo = samples / 'samples/basicdemo'
vendor = samples / '3rdParty'
assets = demo / 'assets'
includes = (demo / 'cpp', sdk / 'OpenXR', vendor / 'khronos/openxr/OpenXR-CTS/src/common',
            vendor / 'tinygltf', samples / 'framework/src/gui', vendor / 'imgui', vendor / 'stb')
cases = ('r50-recovery', 'r49-audit', 'r48-responsive', 'r47-immersion', 'r45-scene-instrument',
         'r43-navigation', 'r36-grasp', 'r32-continuity', 'voice-guide-r24', 'mr-default-r11')


def run_case(case, build_dir, compiler):
    out = build_dir / case
    out.mkdir()
    binary = out / f'hi3d-{case}'
    args = {'r49-audit': [out / 'journal'], 'r36-grasp': [assets / 'ocean'],
            'r32-continuity': [assets / 'ocean'], 'voice-guide-r24': [assets, out]}.get(case, [])
    commands = ([compiler, '-std=c++17', '-O2', '-pthread', '-w', *[f'-I{p}' for p in includes],
                 root / 'tests' / f'hi3d-test-{case}.cpp', '-o', binary], [binary, *args])
    for cmd in commands:
        result = subprocess.run(cmd, cwd=out, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if result.returncode:
            return False, result.stdout
    return True, result.stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('cases', nargs='*', metavar='CASE', help='Omit to run all: ' + ', '.join(cases))
    parser.add_argument('--compiler', default=os.environ.get('CXX', 'clang++'))
    parser.add_argument('--jobs', default=4, type=int)
    args = parser.parse_args()
    selected = tuple(dict.fromkeys(args.cases)) or cases
    if set(selected) - set(cases) or args.jobs < 1:
        parser.error('Unknown case or invalid job count.')
    scratch = root / 'tmp'
    scratch.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='hi3d-tests-', dir=scratch) as work:
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            results = list(pool.map(lambda name: run_case(name, Path(work), args.compiler), selected))
    for case, (passed, output) in zip(selected, results):
        print(f"{'PASS' if passed else 'FAIL'} {case}\n{output.rstrip()}", flush=True)
    return int(not all(passed for passed, _ in results))


if __name__ == '__main__':
    raise SystemExit(main())
