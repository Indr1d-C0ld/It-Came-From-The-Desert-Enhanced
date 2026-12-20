"""Reject incompatible editions before extracting any game data."""
import csv
import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[2]
with (root/'analysis/inputs.tsv').open(encoding='utf-8') as stream:
    entries = list(csv.DictReader(stream, delimiter='\t'))
errors = []
for item in entries:
    path = root / item['file']
    if not path.is_file():
        errors.append('Missing: ' + item['file'])
    elif hashlib.sha256(path.read_bytes()).hexdigest() != item['sha256']:
        errors.append('Unexpected edition: ' + item['file'])
if errors:
    raise SystemExit('\n'.join(errors[:5]) + f'\n{len(errors)} input errors. See README.md.')
print(f'Verified {len(entries)} input files.')
