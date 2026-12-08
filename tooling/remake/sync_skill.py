"""Refresh the infrastructure shipped by the local porting skill."""
from pathlib import Path
import shutil

ROOT=Path(__file__).resolve().parents[2]
if __name__=='__main__':
    skill=ROOT/'.skills/dos-sdl3-remake'
    destination=skill/'assets/remake-workspace'
    if destination.exists():shutil.rmtree(destination)
    for folder in ['tooling/remake','docs']:
        shutil.copytree(ROOT/folder,destination/folder,ignore=shutil.ignore_patterns('__pycache__'))
    for name in ['dependencies.lock.json','bootstrap.bat','build.bat','.gitignore']:
        shutil.copy2(ROOT/name,destination/name)
    shutil.copy2(ROOT/'docs/remake-standard.md',skill/'references/STANDARD.md')
    if (ROOT/'docs/LAUNCHERS.md').exists():
        shutil.copy2(ROOT/'docs/LAUNCHERS.md',skill/'references/LAUNCHERS.md')
    print('Skill infrastructure synchronized')
