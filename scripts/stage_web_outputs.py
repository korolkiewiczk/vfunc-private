"""Give Emscripten outputs the same inherited accessibility as project files.

Emscripten may move private Windows temporary files into the build directory.
Copying their bytes into newly created sibling files retains normal workspace
inheritance, just as release packaging does, without changing directory ACLs.
"""
from pathlib import Path
import shutil
import sys
directory=Path(sys.argv[1])
for name in ['index.html','index.js','index.wasm','index.data']:
    source=directory/name
    staged=directory/(name+'.staged')
    shutil.copy2(source,staged)
    staged.replace(source)
