#!/usr/bin/env python3
"""Re-anchor every conv/ relative link in the docs corpus to a
git-history permalink at SHA 2ccdc65 (the last tree that held conv/
before ADR-0058 deleted it), preserving the link text and adding the
explicit 'retired at' marker the repo's 0056 convention uses."""
import re, pathlib

REPO = pathlib.Path('/home/z/my-project/Planex')
SHA = '2ccdc65'
BASE = f'https://github.com/oldaying/Planex/blob/{SHA}/conv/'
# relative prefixes that can precede conv/ in a markdown link target
PREFIXES = ['../../../', '../../', '../', './', '']

changed = {}
for md in REPO.rglob('*.md'):
    if not str(md).startswith(str(REPO / 'docs')):
        continue
    s = md.read_text()
    orig = s
    def repl(m):
        text, target = m.group(1), m.group(2)
        # strip the leading relative walk to repo root, keep the conv/... tail
        tail = target
        for p in PREFIXES:
            if tail.startswith(p + 'conv/'):
                tail = tail[len(p):]
                break
        if not tail.startswith('conv/'):
            return m.group(0)
        # preserve any #anchor
        frag = ''
        if '#' in tail:
            tail, frag = tail.split('#', 1)
            frag = '#' + frag
        newt = BASE + tail[len('conv/'):] + frag
        # keep the 'retired' marker visible in the link text
        if 'retired' not in text and '退役' not in text and '已删' not in text:
            text = text.rstrip('`') + '` ↔ retired at ' + SHA if text.startswith('`') else text + ' (retired at ' + SHA + ')'
        return f'[{text}]({newt})'
    s = re.sub(r'\[([^\]]*)\]\((([^)]*?)conv/[^)]*)\)', repl, s)
    if s != orig:
        md.write_text(s)
        changed[str(md.relative_to(REPO))] = s.count('retired at ' + SHA)
print('files changed:', len(changed))
for k, v in sorted(changed.items()):
    print(f'  {k}: {v} link(s)')
