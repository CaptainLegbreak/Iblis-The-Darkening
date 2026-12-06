#!/usr/bin/env python3
"""Reads DevilutionX's level tests (test/drlg_l1_test.cpp ... drlg_l4_test.cpp in a DevilutionX checkout) and
writes the cases as C++ for devx_fixtures.cpp (the table kCases, and a function per case setting its quests): the fixture, the level, its seed, TestInitGame's three flags and the
quest states each test sets. The first TestCreateDungeon of each test (ENTRY_MAIN) is the one compared.

    python devx_cases.py DEVILUTIONX_CHECKOUT OUT.inc
"""
import re
import sys

root, out = sys.argv[1], sys.argv[2]
cases = []
funcs = []
for n in (1, 2, 3, 4):
    text = open('%s/test/drlg_l%d_test.cpp' % (root, n)).read()
    for body in re.split(r'\nTEST\(', text)[1:]:
        name = body.split(')', 1)[0]
        fixture = re.search(r'LoadExpectedLevelData\("([^"]+)"\)', body).group(1)
        m = re.search(r'TestInitGame\(([^)]*)\)', body)
        if not m:   # not a level test
            continue
        init = m.group(1)
        flags = [a.strip() == 'true' for a in init.split(',')] if init.strip() else []
        flags += [True, True, False][len(flags):]
        sets = re.findall(r'Quests\[(Q_\w+)\]\._qactive = (QUEST_\w+);', body)
        create = re.search(r'TestCreateDungeon\((\d+), (\d+), ENTRY_MAIN\)', body)
        if not create:
            continue
        code = ' '.join('quests[%s]._qactive = %s;' % s for s in sets)
        funcs.append('static void Quests%d() { %s }' % (len(cases), code))
        cases.append('{ "%s", "%s", %s, %su, %d, %d, %d, Quests%d },' % (
            name, fixture, create.group(1), create.group(2), flags[0], flags[1], flags[2], len(cases)))
open(out, 'w').write('\n'.join(funcs) + '\nstatic const Case kCases[] = {\n' + '\n'.join(cases) + '\n};\n')
print('%d cases' % len(cases))
