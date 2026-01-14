#!/usr/bin/env python3

import sys
import signal

signal.signal(signal.SIGUSR1, signal.SIG_IGN)

print('Running', sys.argv[0], file=sys.stderr)

print(eval(input()))
