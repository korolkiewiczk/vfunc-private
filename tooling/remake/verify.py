"""Verify the shared build contract, PE targets and packaged releases."""
import argparse
import hashlib
from html.parser import HTMLParser
import json
from pathlib import Path
import struct
import subprocess
import zipfile
from bootstrap import ROOT
from website import render
from package import source_file_allowed

class Links(HTMLParser):
    def __init__(self):super().__init__();self.links=[];self.cards=0;self.in_link=False
    def handle_starttag(self,tag,attrs):
        attrs=dict(attrs)
        if tag=='a':
            if self.in_link:raise AssertionError('Nested links')
            self.in_link=True
            if 'href' in attrs:self.links.append(attrs['href'])
        if tag=='article' and attrs.get('class')=='download':self.cards+=1
    def handle_endtag(self,tag):
        if tag=='a':self.in_link=False

def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def tooling():
    lock=json.loads((ROOT/'dependencies.lock.json').read_text())
    for entry in [*lock['packages'].values(),*lock['sdkArtifacts'].values()]:
        assert len(entry['sha256'])==64 and entry['url'].startswith('https://')
    bundled=ROOT/'.skills/dos-sdl3-remake/assets/remake-workspace'
    if bundled.exists():
        for folder in ['tooling/remake','docs']:
            for path in (ROOT/folder).rglob('*'):
                if path.is_file() and '__pycache__' not in path.parts:
                    assert digest(path)==digest(bundled/path.relative_to(ROOT)),str(path)+' differs from skill'
        for name in ['dependencies.lock.json','bootstrap.bat','build.bat','.gitignore']:
            assert digest(ROOT/name)==digest(bundled/name),name+' differs from skill'

def verify(project,release):
    cfg=json.loads((project/'project.json').read_text(encoding='utf-8'))
    assert cfg['standardVersion']==1
    assert (project/'run_windows.vbs').read_bytes()==(ROOT/'tooling/remake/run_windows.vbs').read_bytes(),'GUI launcher differs from standard'
    root_bats={p.name for p in project.glob('*.bat')}
    assert root_bats=={'build.bat','build_dist.bat','package.bat','clean.bat','run_windows.bat','run_dos.bat','run_web.bat'},root_bats
    presets=json.loads((project/'CMakePresets.json').read_text())
    names={p['name'] for p in presets['configurePresets']}
    for target in ['windows-x86','windows-x64','dos32','web','core']:assert target+'-release' in names
    out=project/'build/verification/shell.html';render(project,out)
    page=out.read_text(encoding='utf-8');parser=Links();parser.feed(page)
    assert parser.cards==4 and len([x for x in parser.links if x.startswith('downloads/')])==5
    assert page.count('{{{ SCRIPT }}}')==1 and "new URLSearchParams(location.search).get('test')" not in page
    for option in ['--selftest', '--reference', '--smoketest', '--pacetest', 'URLSearchParams']:
        assert option not in page, 'Diagnostic web route in Release: '+option
    for arch,machine in [('x86',0x14c),('x64',0x8664)]:
        exe=project/'build'/('windows-'+arch+'-release')/cfg['executable']
        if exe.exists():
            data=exe.read_bytes();offset=struct.unpack_from('<I',data,0x3c)[0]
            assert data[offset:offset+4]==b'PE\0\0'
            assert struct.unpack_from('<H',data,offset+4)[0]==machine
            assert struct.unpack_from('<H',data,offset+24+68)[0]==2,'Windows Release game must use GUI subsystem'
            if arch=='x86':assert struct.unpack_from('<HH',data,offset+24+48)==(5,1)
            tool=ROOT/'dependencies'/('windows-'+arch)/'bin/objdump.exe'
            imports=subprocess.check_output([str(tool),'-p',str(exe)],text=True)
            (out.parent/('imports-'+arch+'.txt')).write_text(imports)
            assert 'libstdc++-6.dll' not in imports and 'libgcc_s_' not in imports
            if arch=='x86':
                for symbol in ['GetTickCount64','InitializeCriticalSectionEx','SetThreadDescription','WaitOnAddress','GetSystemTimePreciseAsFileTime','GetDpiForWindow','CancelIoEx']:
                    assert '\t'+symbol+'\n' not in imports,'Post-XP direct import: '+symbol
    if release:
        web=project/'dist/web'
        manifest=json.loads((web/'downloads/manifest.json').read_text())
        assert len(manifest['files'])==5
        for entry in manifest['files']:
            path=web/'downloads'/entry['name']
            assert path.stat().st_size==entry['bytes'] and digest(path)==entry['sha256']
            with zipfile.ZipFile(path) as archive:
                assert archive.testzip() is None
                if entry['name'].endswith('-source.zip'):
                    prefix=cfg['id']+'-source/'+project.name+'/'
                    for name in archive.namelist():
                        if name.startswith(prefix):
                            assert source_file_allowed(Path(name[len(prefix):])), 'Private/generated file in source ZIP: '+name
                    packed_bats={n[len(prefix):] for n in archive.namelist() if n.startswith(prefix) and '/' not in n[len(prefix):] and n.endswith('.bat')}
                    assert packed_bats==root_bats,'Source ZIP contains stale launcher names'
                    for required in ['dependencies.lock.json','tooling/remake/build.py','tooling/remake/site/theme.css',project.name+'/CMakeLists.txt',project.name+'/config/dosbox.conf',project.name+'/run_windows.vbs']:
                        assert any(n.endswith('/'+required) for n in archive.namelist()),required
                if entry['name'].endswith('-original.zip'):
                    for original in (project/'original-game').rglob('*'):
                        if original.is_file():
                            name=next(n for n in archive.namelist() if n.endswith('/'+original.relative_to(project/'original-game').as_posix()))
                            assert archive.read(name)==original.read_bytes()
        actual=Links();actual.feed((web/'index.html').read_text(encoding='utf-8'))
        assert (web/'index.wasm').read_bytes()[:4]==b'\0asm'
        for link in actual.links:
            if link.startswith('downloads/'):assert (web/link).is_file(),link
    print(project.name+': PASS')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tooling-only',action='store_true')
    parser.add_argument('--release',action='store_true')
    parser.add_argument('--project',type=Path)
    args=parser.parse_args();tooling()
    if not args.tooling_only:
        projects=[args.project.resolve()] if args.project else ROOT.glob('*-sdl3')
        projects=list(projects)
        if len(projects)>1:
            for directory in ['', 'scripts']:
                reference={p.name:p.read_bytes() for p in (projects[0]/directory).glob('*.bat')}
                for project in projects[1:]:
                    assert reference=={p.name:p.read_bytes() for p in (project/directory).glob('*.bat')},str(project/directory)+': inconsistent BAT wrappers'
        for project in projects:
            if (project/'project.json').exists():verify(project,args.release)
    print('Shared tooling: PASS')

