#!/usr/bin/env python3
import os
import random
import sys
import signal
import time

time.sleep(0.1)

print('Running', sys.argv[0], file=sys.stderr)

# args is input and pid

with open('output.dat', 'w') as f:
    f.write(' '.join(sys.argv))
    f.write('\n')

with open(sys.argv[1]) as f:
    cmd = f.readline().strip()
    if cmd == 'SIGUSR1':
        os.kill(int(sys.argv[2]), signal.SIGUSR1)
        print('1 + 2')
        exit(int(input()) != 3)
    elif cmd == 'SIGKILL':
        os.kill(int(sys.argv[2]), signal.SIGKILL)
        exit(0)
    elif cmd == 'wrong input':
        print('klasjbfgabflkab')
        exit(0)
    elif cmd == 'solution first':
        print('exit(0)')
        sys.stdout.flush()
        time.sleep(2)
        print('should fail')
    elif cmd == 'checker first':
        print('print(eval(input()))')
    else:
        x = random.randint(100000000000000000000000000000000, 1000000000000000000000000000000000)
        y = random.randint(100000000000000000000000000000000, 1000000000000000000000000000000000)
        print(f'{x} + {y}')
        exit(int(input()) != x + y)
