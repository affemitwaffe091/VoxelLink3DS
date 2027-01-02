#!/usr/bin/env python3
"""Build a private native graphics catalog from a verified official client JAR.

No executable Java code is run. Existing outputs are never overwritten.
This is the host projector; the N3DS downloader acquires the same source files
but does not yet execute the complete model conversion natively.
"""
import argparse
import hashlib
import pathlib
import subprocess
import sys
import json
import os

def digest(path, algorithm):
    h = hashlib.new(algorithm)
    with path.open('rb') as f:
        for chunk in iter(lambda: f.read(65536), b''):
            h.update(chunk)
    return h.hexdigest()

def verified(path, algorithm, expected, size=None):
    if not path.is_file() or path.is_symlink() or (size is not None and path.stat().st_size != size):
        raise SystemExit(f'File missing or size mismatch: {path.name}')
    if digest(path, algorithm) != expected:
        raise SystemExit(f'Digest mismatch: {path.name}')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('client', type=pathlib.Path)
    parser.add_argument('reports', type=pathlib.Path, help='Official server reports for Java 26.4.1')
    parser.add_argument('output', type=pathlib.Path, help='New private output directory')
    parser.add_argument('--authorized', action='store_true', required=True)
    a = parser.parse_args()
    blocks, registries = a.reports/'blocks.json', a.reports/'registries.json'
    verified(a.client, 'sha1', 'c51ee711a01fe08367403248f57ab6be85b372ac', 42629497)
    verified(blocks, 'sha256', '0d77188e52156b52e77e90d706071add8d1873a6f3af673f73535eca1629f2c4')
    registry_sha = 'de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3'
    verified(registries, 'sha256', registry_sha)
    a.output.mkdir(mode=0o700, parents=False, exist_ok=False)
    os.umask(0o077)
    tools = pathlib.Path(__file__).resolve().parent
    def run(script, *args):
        return subprocess.check_output([sys.executable, str(tools/script), *map(str,args)], text=True)
    print(run('project_full_vanilla.py', a.client, blocks, a.output/'full-vanilla-m8.vft',
              '--protocol', 779, '--authorized', '--fluid-animation', a.output/'m8-fluid-779.vfa'), end='')
    print(run('project_biome_kinds.py', blocks, a.output/'m8-vanilla-779.vtk', '--protocol', 779), end='')
    print(run('project_flow_sprites.py', a.client, a.output/'m8-flow-779.vff', '--protocol', 779, '--authorized'), end='')
    print(run('project_visual_types.py', registries, a.output/'vanilla-779-types.vrs', '--protocol', 779,
              '--expected-sha256', registry_sha, '--authorized'), end='')
    print(run('project_sound_cues.py', '--registries', registries, '--output', a.output/'vanilla-779.vse',
              '--protocol', 779, '--authorized'), end='')
    manifest = {f.name: {'size': f.stat().st_size, 'sha256': digest(f, 'sha256')} for f in sorted(a.output.iterdir())}
    with (a.output/'projection-receipt.json').open('x') as out:
        json.dump({'protocol': 779, 'version': '26.4.1', 'source': 'verified official client JAR',
                   'complete_game_install': False, 'files': manifest}, out, indent=2)
        out.write('\n')
    print(f'Prepared {len(manifest)} private files; remaining gameplay tables still required.')
if __name__ == '__main__':
    main()
