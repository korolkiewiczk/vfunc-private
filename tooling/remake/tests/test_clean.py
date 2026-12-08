"""Exercise cleanup against isolated generated trees, never real game builds."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[3]
CLEAN=ROOT/'tooling/remake/clean.ps1'

class CleanupTests(unittest.TestCase):
    def test_scopes_preview_and_source_preservation(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads',prefix='clean-test-') as temporary:
            workspace=Path(temporary);game=workspace/'game with spaces'
            for name in ['src/keep.cpp','original-game/KEEP.EXE','project.json','CMakeLists.txt','build/cache.bin','dist/keep.zip']:
                p=game/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text('keep')
            shared=workspace/'dependencies/keep.bin';shared.parent.mkdir();shared.write_text('keep')
            def clean(*args):
                return subprocess.run(['powershell','-NoProfile','-ExecutionPolicy','Bypass','-File',str(CLEAN),'-Project',str(game),*args],capture_output=True,text=True)
            result=clean('-Scope','All','-WhatIf');self.assertEqual(result.returncode,0,result.stderr)
            self.assertTrue((game/'build/cache.bin').exists());self.assertTrue((game/'dist/keep.zip').exists())
            result=clean();self.assertEqual(result.returncode,0,result.stderr)
            self.assertFalse((game/'build').exists());self.assertTrue((game/'dist/keep.zip').exists())
            result=clean('-Scope','All');self.assertEqual(result.returncode,0,result.stderr)
            self.assertFalse((game/'dist').exists())
            for p in [game/'src/keep.cpp',game/'original-game/KEEP.EXE',shared]:self.assertEqual(p.read_text(),'keep')

    def test_invalid_project_rejected(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads',prefix='clean-invalid-') as temporary:
            path=Path(temporary);(path/'build').mkdir();sentinel=path/'build/keep';sentinel.write_text('keep')
            result=subprocess.run(['powershell','-NoProfile','-ExecutionPolicy','Bypass','-File',str(CLEAN),'-Project',str(path)],capture_output=True)
            self.assertNotEqual(result.returncode,0);self.assertTrue(sentinel.exists())

if __name__=='__main__':unittest.main()
