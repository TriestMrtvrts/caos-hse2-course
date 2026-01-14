#!/usr/bin/env python3
import os
import sys
from pathlib import Path

try:
    input()
except Exception as e:
    print('Its OK to get an', file=sys.stderr)
    print(e, file=sys.stderr)
    pass

with open(sys.argv[2], 'w') as f:
    pass

if not os.path.isfile('output.dat'):
    print('Interactor did not run', file=sys.stderr)
    exit(1)
with open('output.dat') as f:
    name, input_file, pid = f.read().split()
input_file = str(Path(input_file).resolve())
if name != '../test_interactor.py':
    print('Wrong name', file=sys.stderr)
    exit(1)
if input_file != sys.argv[1]:

    print(f'Wrong input_file: {input_file} != {sys.argv[1]}', file=sys.stderr)
    exit(1)
try:
    int(pid)
except Exception:
    print('Wrong pid', file=sys.stderr)
    raise
