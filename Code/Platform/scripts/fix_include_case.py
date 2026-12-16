#!/usr/bin/env python3
"""Rewrite #include "x.h" lines so the file name matches the case on disk.

Windows ignores case in file names; Linux and the Vita don't. For each quoted
include in the given source directories, look for a header with the same name
(ignoring case) in the including file's directory and the other engine
directories, and fix the spelling if exactly one match is found.

Usage: fix_include_case.py <Code dir> <module dir> [<module dir> ...]
"""
import os
import re
import sys

INCLUDE_RE = re.compile(rb'^(\s*#\s*include\s*")([^"]+)(")', re.M)
SRC_EXT = ('.cpp', '.c', '.h', '.hpp', '.inl')


def main():
    code = os.path.abspath(sys.argv[1])
    modules = [os.path.join(code, m) for m in sys.argv[2:]]
    search_dirs = [os.path.join(code, d) for d in sorted(os.listdir(code))
                   if os.path.isdir(os.path.join(code, d)) and d not in ('Tools',)]
    search_dirs.append(os.path.join(code, 'Platform', 'include'))
    index = {}
    for d in search_dirs:
        for f in os.listdir(d):
            index.setdefault((d, f.lower()), f)

    changed = 0
    for mod in modules:
        for root, _, files in os.walk(mod):
            for name in files:
                if not name.lower().endswith(SRC_EXT):
                    continue
                path = os.path.join(root, name)
                data = open(path, 'rb').read()

                def repl(m):
                    inc = m.group(2).decode('latin-1').replace('\\', '/')
                    head, base = os.path.split(inc)
                    if head:
                        return m.group(0)
                    if os.path.exists(os.path.join(root, base)):
                        return m.group(0)
                    hits = set()
                    for d in [root] + search_dirs:
                        real = index.get((d, base.lower())) if d in search_dirs else None
                        if real is None and d == root:
                            for f in os.listdir(root):
                                if f.lower() == base.lower():
                                    real = f
                        if real:
                            hits.add(real)
                            if d == root:
                                break
                    if len(hits) == 1:
                        real = hits.pop()
                        if real != base:
                            return m.group(1) + real.encode('latin-1') + m.group(3)
                    return m.group(0)

                new = INCLUDE_RE.sub(repl, data)
                if new != data:
                    open(path, 'wb').write(new)
                    changed += 1
    print(f'fixed includes in {changed} files')


if __name__ == '__main__':
    main()
