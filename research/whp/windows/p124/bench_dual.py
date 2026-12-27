"""Alternate real DOS VGA tests against the very same executable."""
from pathlib import Path
import hashlib
import os
import statistics
import subprocess
import sys
import time
import re

worker = Path('ntvdm.exe')
digest = hashlib.sha256(worker.read_bytes()).hexdigest()
times = {'whp': [], 'ccpu40': []}
with open('dual.tsv', 'w') as log:
    print('round', 'cpu', 'invoke_seconds', 'total_seconds', 'sha256', sep='\t', file=log)
    for n in range(5):
        for cpu in (list(times) if n % 2 == 0 else reversed(times)):
            start = time.perf_counter()
            trial = subprocess.run([sys.executable, 'bench.py'], check=True,
                           env={**os.environ, 'PROBE_ENGINE': cpu}, stdout=subprocess.PIPE, text=True)
            elapsed = time.perf_counter() - start
            trace = Path('vga.trace').read_text()
            assert ('engine ccpu' if cpu == 'ccpu40' else 'engine whp') in trace
            assert hashlib.sha256(worker.read_bytes()).hexdigest() == digest
            seconds = float(re.search(r"seconds ([\d.]+) rc 42", trial.stdout)[1])
            times[cpu].append(seconds)
            print(n, cpu, f'{seconds:.6f}', f'{elapsed:.6f}', digest, sep='\t', file=log, flush=True)
for cpu, samples in times.items():
    print(cpu, statistics.median(samples))
