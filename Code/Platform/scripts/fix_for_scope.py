#!/usr/bin/env python3
"""Fix MSVC 6 for-loop scoping, one compiler log at a time.

Visual C++ 6 kept a variable declared in a for statement alive after the loop,
so code like
    for (int i = 0; i < n; ++i) {...}
    for (i = 0; i < m; ++i) {...}
compiled there but not on a standard compiler. This script reads a GCC log,
and for each "'x' was not declared in this scope" error it finds the closest
earlier "for (TYPE x = ..." in the same file and hoists the declaration out
of the for statement:
    int i; for (i = 0; i < n; ++i) {...}
which gives exactly the MSVC 6 behaviour. Run it repeatedly until it reports
no changes, then rebuild to confirm.

Usage: fix_for_scope.py <gcc log>
"""
import collections
import re
import sys

ERR = re.compile(r"^([^:\s]+):(\d+):\d+: error: '(\w+)' was not declared in this scope", re.M)
OVERLOAD = re.compile(r"^([^:\s]+):(\d+):\d+: error: overloaded function with no contextual type information", re.M)
LOOKBACK = 400


def main():
    log = open(sys.argv[1], encoding='utf-8', errors='replace').read()
    wanted = collections.defaultdict(set)
    for path, line, name in ERR.findall(log):
        wanted[path].add((int(line), name))
    # A loop variable called "index" or "rindex" resolves to the C library
    # function of that name instead of failing, which shows up as this error.
    for path, line in OVERLOAD.findall(log):
        text = open(path, encoding='latin-1').read().split('\n')[int(line) - 1]
        for name in ('index', 'rindex'):
            if re.search(r'\b' + name + r'\b', text):
                wanted[path].add((int(line), name))

    total = 0
    for path, errs in wanted.items():
        lines = open(path, encoding='latin-1').read().split('\n')
        done = set()
        for line_no, name in sorted(errs):
            decl = re.compile(r'for\s*\(\s*((?:const\s+)?(?:unsigned\s+|signed\s+)?[A-Za-z_][\w:]*(?:\s*<[^;()]*>)?\s*\**)\s*\b' + name + r'\b\s*(=|;)')
            for i in range(line_no - 2, max(-1, line_no - 2 - LOOKBACK), -1):
                m = decl.search(lines[i])
                if not m:
                    continue
                if (i, name) in done:
                    break
                type_ = m.group(1).strip()
                if type_ in ('return', 'else', 'case'):
                    break
                start = m.start()
                indent = re.match(r'\s*', lines[i]).group(0)
                before = lines[i][:start]
                rest = lines[i][m.end(1):]
                new_line = before + type_ + ' ' + name + '; for (' + rest.lstrip()
                lines[i] = new_line
                done.add((i, name))
                total += 1
                print(f'{path}:{i + 1}: hoisted {type_} {name}')
                break
        open(path, 'w', encoding='latin-1').write('\n'.join(lines))
    print(f'{total} declarations hoisted')


if __name__ == '__main__':
    main()
