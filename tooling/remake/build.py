"""Shared build entry point; dependencies are bootstrapped before configuring."""
import argparse
import json
import os
from pathlib import Path
import subprocess
from bootstrap import ROOT, bootstrap

def environment(target, project):
    env = os.environ.copy()
    dep = ROOT / 'dependencies'
    paths = [dep / 'cmake/bin', dep / 'ninja']
    if target == 'windows-x86': paths += [dep / 'windows-x86/bin']
    if target == 'dos32': paths += [dep / 'djgpp/bin']
    if target in ('windows-x64', 'core'):
        paths += [dep / 'windows-x64/bin']
    if target == 'web':
        sdk = dep / 'emsdk'
        env['EMSDK'] = str(sdk)
        env['EM_CONFIG'] = str(sdk / '.emscripten')
        env['EM_CACHE'] = str(project / 'build/emscripten-cache')
        env['EMSDK_PYTHON'] = __import__('sys').executable
        paths += [sdk / 'upstream/emscripten']
        paths += [p.parent for p in (sdk / 'node').glob('*/bin/node.exe')]
        paths += [p.parent for p in (sdk / 'node').glob('*/node.exe')]
    env['PATH'] = os.pathsep.join(map(str,paths)) + os.pathsep + env.get('PATH', '')
    env['PYTHONDONTWRITEBYTECODE'] = '1'
    return env

def build(project, target, config, test=False, fresh=False):
    bootstrap(target)
    env = environment(target, project)
    cmake = ROOT / 'dependencies/cmake/bin/cmake.exe'
    preset = target + '-' + config.lower()
    command=[str(cmake), '--preset', preset, '-DPython3_EXECUTABLE=' + __import__('sys').executable]
    cache = project / 'build' / preset / 'CMakeCache.txt'
    if cache.exists():
        cached_source = next((line.split('=', 1)[1] for line in cache.read_text(errors='replace').splitlines()
                              if line.startswith('CMAKE_HOME_DIRECTORY:INTERNAL=')), None)
        if cached_source and os.path.normcase(os.path.normpath(cached_source)) != os.path.normcase(os.path.normpath(str(project.resolve()))):
            fresh = True
    if fresh: command.append('--fresh')
    subprocess.run(command, cwd=project, env=env, check=True)
    subprocess.run([str(cmake), '--build', '--preset', preset, '--parallel', str(min(os.cpu_count() or 2, 8))], cwd=project, env=env, check=True)
    if target == 'dos32':
        import shutil
        shutil.copy2(ROOT / 'dependencies/cwsdpmi/bin/CWSDPMI.EXE', project / 'build' / preset / 'CWSDPMI.EXE')
    if test:
        subprocess.run([str(cmake.with_name('ctest.exe')), '--test-dir', str(project/'build'/preset), '--output-on-failure'], env=env, check=True)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path)
    parser.add_argument('--target', choices=['all','windows-x86','windows-x64','dos32','web','core'], default='all')
    parser.add_argument('--config', choices=['Release','Debug'], default='Release')
    parser.add_argument('--test', action='store_true')
    parser.add_argument('--fresh', action='store_true', help='Configure without the previous CMake cache')
    args = parser.parse_args()
    if args.target in ('all', 'dos32') and args.config == 'Debug':
        parser.error('DOS32 currently supports Release; use --config Release')
    if args.test and args.target != 'core':
        parser.error('--test runs native core tests; use --target core --test')
    projects = [args.project.resolve()] if args.project else [p for p in ROOT.glob('*-sdl3') if (p/'project.json').exists()]
    targets = ['windows-x86','windows-x64','dos32','web'] if args.target == 'all' else [args.target]
    for project in projects:
        for target in targets: build(project,target,args.config,args.test,args.fresh)

if __name__ == '__main__': main()
