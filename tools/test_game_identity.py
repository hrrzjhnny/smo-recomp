"""Game identity (runtime/game_identity.h): only Super Mario Odyssey 1.3.0 is accepted for setup and compilation; its
1.0.0 base game is refused by name, other builds with their ID (issue #1). Also checks the start screen and main.c take
their answer from that header, not a table of their own. Fake NSO headers in a scratch folder; no game files used."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory() as directory:
    directory = Path(directory)
    exe = directory / ('game-identity-test.exe' if os.name == 'nt' else 'game-identity-test')
    for cc, std in ((os.environ.get('CC', 'clang'), '-std=gnu11'), (os.environ.get('CXX', 'clang++'), '-std=gnu++17')):
        src = ['tools/test_game_identity.c'] if std.endswith('11') else ['-x', 'c++', 'tools/test_game_identity.c']
        subprocess.run(shlex.split(cc) + [std, '-Wall', '-Werror', '-Iruntime'] + src + ['-o', str(exe)],
                       cwd=ROOT, check=True)
        scratch = directory / 'scratch'
        scratch.mkdir(exist_ok=True)
        run = subprocess.run([str(exe), str(scratch)], capture_output=True, text=True)
        print(run.stderr + run.stdout, end='')
        assert run.returncode == 0 and 'all checks passed' in run.stdout, f'game identity test failed ({std})'

# The supported build id must agree with the generator's (tools/smo_patches.py SMO_BUILDS: what gen.py patches)
smo = (ROOT / 'tools/smo_patches.py').read_text()
header = (ROOT / 'runtime/game_identity.h').read_text()
m = re.search(r'\{\{([^}]*)\}, "Super Mario Odyssey", "1\.3\.0", true', header)
assert m, 'Super Mario Odyssey 1.3.0 entry not found in game_identity.h'
bid = ''.join(b.strip()[2:] for b in m.group(1).split(','))
assert f"'{bid}': '1.3.0'" in smo, f'{bid} is not tools/smo_patches.py SMO_BUILDS\'s 1.3.0'

# The start screen and main.c take the answer from the header: no build table of their own that could let another
# game's files through again (the ancestor's v0.0.24 launcher accepted Arceus 1.1.1, Z-A and Link's Awakening)
launcher = (ROOT / 'runtime/ui/launcher.mm').read_text()
main = (ROOT / 'runtime/main.c').read_text()
assert 'return game_identity_supported(id);' in launcher
for src, name in ((launcher, 'launcher.mm'), (main, 'main.c')):
    for other in ('0xb4, 0x24, 0xbe, 0x15', '0x3c, 0xa1, 0x2d, 0xfa', '0x70, 0x9b, 0xfd, 0x66'):
        assert other not in src, f'{name} still lists another game\'s build id ({other})'
# every compile goes through build_game_code, which checks the identity before gamebuild_run
assert launcher.count('gamebuild_run(') == 1
body = launcher[launcher.index('static bool build_game_code(void)'):]
assert body.index('build_id_ok(g_root + "/exefs/main")') < body.index('gamebuild_run(')
print('Super Mario Odyssey 1.3.0 is set up and compiled; the 1.0.0 base game and other builds are refused')
