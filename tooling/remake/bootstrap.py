"""Install verified, pinned Windows-host toolchains into the workspace."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[2]

def install(name, lock):
    entry = lock['packages'][name]
    dest = ROOT / 'dependencies' / name
    stamp = dest / '.remake-package.json'
    if stamp.exists():
        if json.loads(stamp.read_text()) != entry:
            raise RuntimeError(f'{dest}: dependency differs from lock; inspect before removing it')
        for required in entry['required']:
            if not (dest / required).is_file():
                raise RuntimeError(f'{dest}: missing {required}; remove incomplete dependency and bootstrap again')
        return dest
    cache = ROOT / '.downloads' / entry['archive']
    cache.parent.mkdir(parents=True, exist_ok=True)
    if not cache.exists():
        print('Downloading', name, flush=True)
        temporary = cache.with_suffix('.part')
        with urllib.request.urlopen(entry['url'], timeout=120) as response, temporary.open('wb') as out:
            shutil.copyfileobj(response, out)
        temporary.replace(cache)
    if hashlib.sha256(cache.read_bytes()).hexdigest() != entry['sha256']:
        raise RuntimeError(f'{cache}: SHA-256 mismatch')
    if dest.exists():
        raise RuntimeError(f'{dest}: unverified installation; inspect/remove it before retrying')
    temporary = ROOT / 'dependencies' / (name + '.staging')
    if temporary.exists():
        shutil.rmtree(temporary)
    temporary.mkdir(parents=True)
    if name in ('windows-x86', 'windows-x64'):
        # The upstream self-extracting archive supports unattended extraction.
        subprocess.run([str(cache), '-y', '-o' + str(temporary)], check=True)
    else:
        with zipfile.ZipFile(cache) as archive:
            for member in archive.namelist():
                target = (temporary / member).resolve()
                if not target.is_relative_to(temporary.resolve()):
                    raise RuntimeError('Unsafe archive member: ' + member)
            archive.extractall(temporary)
    content = temporary / entry.get('stripRoot', '')
    for required in entry['required']:
        if not (content / required).is_file():
            raise RuntimeError(f'{name}: expected {required}')
    content.rename(dest)
    if temporary.exists():
        temporary.rmdir()
    stamp.write_text(json.dumps(entry, indent=2))
    return dest

def bootstrap(target):
    if os.name != 'nt':
        raise RuntimeError('This bootstrap supports Windows x64 hosts; see docs/remake-standard.md')
    lock = json.loads((ROOT / 'dependencies.lock.json').read_text())
    names = [] if target == 'dosbox' else ['cmake', 'ninja', 'sdl']
    if target in ('all', 'windows-x86'): names += ['windows-x86']
    if target in ('all', 'windows-x64', 'core'): names += ['windows-x64']
    if target in ('all', 'dos32'): names += ['djgpp', 'cwsdpmi']
    if target in ('all', 'dos32', 'dosbox'): names += ['dosbox-x']
    if target in ('all', 'web'): names += ['emsdk']
    for name in names: install(name, lock)
    for name in ('windows-x86', 'windows-x64'):
        if name in names:
            compiler = ROOT / 'dependencies' / name / 'bin/gcc.exe'
            actual = subprocess.check_output([str(compiler), '-dumpfullversion'], text=True).strip()
            machine = subprocess.check_output([str(compiler), '-dumpmachine'], text=True).strip()
            expected = 'i686-w64-mingw32' if name == 'windows-x86' else 'x86_64-w64-mingw32'
            if actual != '14.2.0' or machine != expected:
                raise RuntimeError('Pinned compiler identity mismatch: ' + actual + ' ' + machine)
    if target in ('all', 'web'):
        sdk = ROOT / 'dependencies/emsdk'
        version = lock['emscripten']
        if not (sdk / 'upstream/emscripten/emcc.py').exists():
            for entry in lock['sdkArtifacts'].values():
                cache = ROOT / '.downloads' / entry['archive']
                if not cache.exists():
                    with urllib.request.urlopen(entry['url'], timeout=120) as response, cache.with_suffix('.part').open('wb') as out:
                        shutil.copyfileobj(response, out)
                    cache.with_suffix('.part').replace(cache)
                if hashlib.sha256(cache.read_bytes()).hexdigest() != entry['sha256']:
                    raise RuntimeError('SDK archive SHA-256 mismatch: ' + str(cache))
                (sdk / 'downloads').mkdir(exist_ok=True)
                shutil.copy2(cache, sdk / 'downloads' / entry['sdkFilename'])
            subprocess.run([sys.executable, str(sdk / 'emsdk.py'), 'install', version], check=True)
        if not (sdk / '.emscripten').exists():
            subprocess.run([sys.executable, str(sdk / 'emsdk.py'), 'activate', version], check=True)
        actual = (sdk / 'upstream/emscripten/emscripten-version.txt').read_text().strip().strip('"')
        if actual != version: raise RuntimeError('Emscripten version mismatch: ' + actual)
    return lock

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--target', choices=['all','windows-x86','windows-x64','dos32','dosbox','web','core'], default='all')
    bootstrap(parser.parse_args().target)
