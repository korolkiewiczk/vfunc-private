"""Create complete standalone downloads and a clean web release."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
from contextlib import contextmanager
import uuid
import zipfile
import fnmatch
from bootstrap import ROOT, bootstrap

def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()

# Source downloads are public artifacts, independent of Git's ignore settings.
SOURCE_EXCLUDED_DIRS = {'build', 'dist', 'external', 'out', 'dependencies',
    '.downloads', '__pycache__', '.git', '.vs', '.vscode', '.idea', '.aws', '.ssh'}
SOURCE_EXCLUDED_FILES = ('.env', '.env.*', '*.pem', '*.key', '*.pfx', '*.p12',
    '*.pyc', '*.pyo', '*.log', '*.err', '*.tmp', '*.part', '*.obj', '*.o',
    '*.pdb', '*.ilk', 'CMakeUserPresets.json', 'Thumbs.db', '.DS_Store')

def source_file_allowed(relative):
    return not (any(part.lower() in SOURCE_EXCLUDED_DIRS for part in relative.parts[:-1])
        or any(fnmatch.fnmatchcase(relative.name.lower(), pattern.lower())
               for pattern in SOURCE_EXCLUDED_FILES))

@contextmanager
def staging(dist):
    # Normal inherited workspace ACLs must survive moving the staged release.
    # TemporaryDirectory on Python 3.13 Windows creates private ACLs instead.
    path=dist/('.staging-'+uuid.uuid4().hex)
    path.mkdir()
    try: yield path
    finally:
        if path.exists():shutil.rmtree(path)

def copy(source,destination):
    if not source.is_file(): raise FileNotFoundError(source)
    destination.parent.mkdir(parents=True,exist_ok=True)
    shutil.copy2(source,destination)

def archive(directory,output):
    with zipfile.ZipFile(output,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for path in sorted(directory.rglob('*')):
            if path.is_file():
                info=zipfile.ZipInfo(directory.name+'/'+path.relative_to(directory).as_posix(),(2026,1,1,0,0,0))
                info.compress_type=zipfile.ZIP_DEFLATED;info.external_attr=0o100644<<16
                z.writestr(info,path.read_bytes())
    with zipfile.ZipFile(output) as z:
        if z.testzip(): raise RuntimeError('Corrupt ZIP: '+str(output))
    return dict(name=output.name,bytes=output.stat().st_size,sha256=sha(output))

def package(project):
    bootstrap('all')
    cfg=json.loads((project/'project.json').read_text(encoding='utf-8'))
    ident=cfg['id']
    dist=project/'dist';dist.mkdir(exist_ok=True)
    # Fresh staging avoids carrying settings and stale artifacts into a release.
    with staging(dist) as stage:
        web=stage/'web';downloads=web/'downloads';downloads.mkdir(parents=True)
        for name in ['index.html','index.js','index.wasm','index.data']:
            copy(project/'build/web-release'/name,web/name)
        for asset in cfg.get('webAssets', []):
            copy(project/asset['source'], web/asset['destination'])
        entries=[]
        for platform in ['dos32','windows-x86','windows-x64']:
            out=stage/(ident+'-'+platform);out.mkdir()
            copy(project/'build'/(platform+'-release')/cfg['executable'],out/cfg['executable'])
            for asset in cfg['assets']:
                source_asset=project/asset['source']
                target_asset=out/asset['destination']
                if source_asset.is_dir():
                    shutil.copytree(source_asset,target_asset)
                else:
                    copy(source_asset,target_asset)
            copy(ROOT/'dependencies/sdl/LICENSE.txt',out/'SDL-LICENSE.txt')
            if (project/'LICENSE').exists():copy(project/'LICENSE',out/'LICENSE')
            if platform=='dos32':
                for src,dst in [('bin/CWSDPMI.EXE','CWSDPMI.EXE'),('bin/cwsdpmi.doc','CWSDPMI.DOC')]:
                    copy(ROOT/'dependencies/cwsdpmi'/src,out/dst)
                profile=project/'config/dosbox.conf'
                copy(profile,out/'dosbox.conf')
                (out/'PLAY.BAT').write_bytes(('@echo off\r\n'+cfg['executable']+' %1 %2 %3 %4 %5 %6 %7 %8 %9\r\n').encode('ascii'))
            else:
                copy(ROOT/'dependencies'/platform/'COPYING.MinGW-w64-runtime.txt',out/'MinGW-runtime-license.txt')
                (out/'RUN.BAT').write_bytes(('@echo off\r\ncd /d "%~dp0"\r\nstart "" "%~dp0'+cfg['executable']+'" %*\r\n').encode('ascii'))
                quoting=(ROOT/'tooling/remake/run_windows.vbs').read_text(encoding='utf-8').split('Function QuoteArg(value)',1)[1]
                launcher='''Option Explicit
Dim fs, shell, root, args, item
Set fs = CreateObject("Scripting.FileSystemObject")
Set shell = CreateObject("WScript.Shell")
root = fs.GetParentFolderName(WScript.ScriptFullName)
shell.CurrentDirectory = root
args = ""
For Each item In WScript.Arguments
    args = args & " " & QuoteArg(item)
Next
'''
                launcher+='shell.Run QuoteArg(fs.BuildPath(root, "'+cfg['executable']+'")) & args, 1, False\n\nFunction QuoteArg(value)'+quoting
                (out/'run_windows.vbs').write_text(launcher,encoding='ascii')
            requirement='DOS32 with DPMI' if platform=='dos32' else cfg['windowsX86Minimum' if platform=='windows-x86' else 'windowsX64Minimum']
            (out/'README.txt').write_text(cfg['title']+'\n'+requirement+'\nExtract all files and run '+cfg['executable']+'.\n',encoding='utf-8')
            entries.append(archive(out,downloads/(ident+'-'+platform+'.zip')))
        original=stage/(ident+'-original')
        shutil.copytree(project/'original-game',original)
        if not list(original.rglob('*.EXE')):raise RuntimeError('Missing original game')
        entries.append(archive(original,downloads/(ident+'-original.zip')))
        source=stage/(ident+'-source');game=source/project.name;game.mkdir(parents=True)
        for path in project.rglob('*'):
            rel=path.relative_to(project)
            if not source_file_allowed(rel):continue
            if path.is_symlink():raise RuntimeError('Source packages cannot contain symlinks: '+str(path))
            if path.is_file():copy(path,game/rel)
        shutil.copytree(ROOT/'tooling/remake',source/'tooling/remake',ignore=shutil.ignore_patterns('__pycache__'))
        for name in ['dependencies.lock.json','bootstrap.bat','build.bat','.gitignore']:
            copy(ROOT/name,source/name)
        shutil.copytree(ROOT/'docs',source/'docs')
        # Only the bundled game exists in a standalone source archive.
        entries.append(archive(source,downloads/(ident+'-source.zip')))
        (downloads/'manifest.json').write_text(json.dumps(dict(files=entries),indent=2)+'\n')
        index = web/'index.html'
        page = index.read_text(encoding='utf-8')
        for entry in entries:
            marker = 'data-file="' + entry['name'] + '"></span>'
            size = f" \u00b7 {(entry['bytes'] + 999) // 1000:,} kB".replace(',', ' ')
            page = page.replace(marker, marker.replace('></span>', '>' + size + '</span>'))
            marker = 'data-file=' + entry['name'] + '></span>'
            page = page.replace(marker, marker.replace('></span>', '>' + size + '</span>'))
        index.write_text(page, encoding='utf-8')
        copy(ROOT/'dependencies/sdl/LICENSE.txt',web/'SDL-LICENSE.txt')
        # Publish the staged directory only after all required inputs passed.
        destination=dist/'web'
        if destination.exists():shutil.rmtree(destination)
        shutil.move(str(web),destination)
        for platform in ['dos32','windows-x86','windows-x64']:
            destination=dist/platform
            if destination.exists():shutil.rmtree(destination)
            shutil.move(str(stage/(ident+'-'+platform)),destination)
        print(destination)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project',type=Path)
    args=parser.parse_args()
    for project in ([args.project.resolve()] if args.project else [p for p in ROOT.glob('*-sdl3') if (p/'project.json').exists()]):package(project)
