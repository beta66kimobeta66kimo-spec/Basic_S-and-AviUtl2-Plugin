"""Report logical bytes by root entry, including .git. Redirect outside the checkout."""
import csv
import os
import stat
import sys
from collections import Counter
from pathlib import Path

def count(folder, key):
    with os.scandir(folder) as entries:
        for entry in entries:
            info = entry.stat(follow_symlinks=False)
            if entry.is_symlink() or getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                print("excluded link", entry.path, file=sys.stderr)
                continue
            if stat.S_ISDIR(info.st_mode):
                count(entry.path, key or entry.name)
            elif stat.S_ISREG(info.st_mode):
                bucket = key or '(root files)'
                sizes[bucket] += info.st_size
                files[bucket] += 1

if __name__ == '__main__':
    if not Path('CONSTITUTION.md').is_file():
        raise SystemExit('Run at project root')
    sizes, files = Counter(), Counter()
    count('.', None)
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(['directory', 'files', 'logical_bytes'])
    for name in sorted(sizes):
        writer.writerow([name, files[name], sizes[name]])
    writer.writerow(['TOTAL', sum(files.values()), sum(sizes.values())])
