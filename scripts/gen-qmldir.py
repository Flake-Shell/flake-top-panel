#!/usr/bin/env python3
"""Regenerates the qmldir file of every QML module under res/shell/flake.

Every directory that holds .qml files is a module whose URI is its path
relative to res/shell, dotted. Files that declare `pragma Singleton` are
listed as singletons. Run it after adding or removing a QML file:

    python3 scripts/gen-qmldir.py
"""
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'res', 'shell')
SINGLETON = re.compile(r'^\s*pragma\s+Singleton\b', re.M)

for directory, _, files in os.walk(os.path.join(ROOT, 'flake')):
    qml = sorted(f for f in files if f.endswith('.qml') and f[0].isupper())
    if not qml:
        continue
    uri = os.path.relpath(directory, ROOT).replace(os.sep, '.')
    lines = [f'module {uri}']
    for name in qml:
        with open(os.path.join(directory, name), encoding='utf-8') as fh:
            is_singleton = bool(SINGLETON.search(fh.read()))
        prefix = 'singleton ' if is_singleton else ''
        lines.append(f'{prefix}{name[:-4]} 1.0 {name}')
    with open(os.path.join(directory, 'qmldir'), 'w', encoding='utf-8') as fh:
        fh.write('\n'.join(lines) + '\n')
