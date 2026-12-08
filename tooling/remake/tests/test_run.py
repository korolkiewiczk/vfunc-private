"""Launcher regressions: port collisions, game routes and browser dispatch."""
from contextlib import ExitStack
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch
import urllib.error
import urllib.request

ROOT=Path(__file__).resolve().parents[3]
sys.path.insert(0,str(ROOT/'tooling/remake'))
import run as launcher

class LauncherTests(unittest.TestCase):
    def test_windows_launcher_returns_after_spawn_unless_wait_requested(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary:
            project=Path(temporary);directory=project/'build/windows-x86-release';directory.mkdir(parents=True)
            (directory/'game.exe').touch()
            (project/'project.json').write_text(json.dumps(dict(executable='game.exe')))
            for option,expected in [([],0),(['--wait'],7)]:
                with patch.object(sys,'argv',['run','--project',str(project),'--target','windows','--arch','x86',*option]),patch.object(launcher.subprocess,'Popen') as spawn:
                    spawn.return_value.wait.return_value=7
                    self.assertEqual(launcher.main(),expected)
                    spawn.assert_called_once_with([str(directory/'game.exe')],cwd=directory)
                    self.assertEqual(spawn.return_value.wait.call_count,1 if option else 0)

    def test_old_python_server_already_occupying_port_is_not_reused(self):
        with launcher.http.server.ThreadingHTTPServer(('127.0.0.1',0),launcher.http.server.SimpleHTTPRequestHandler) as old:
            with launcher.create_web_server(ROOT,'newgame',old.server_port) as new:
                self.assertNotEqual(old.server_port,new.server_port)

    def test_two_games_on_same_requested_port_never_serve_each_other(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary, ExitStack() as stack:
            root=Path(temporary)
            for ident in ['maze','maniac']:
                directory=root/ident;directory.mkdir();(directory/'index.html').write_text(ident)
            first=stack.enter_context(launcher.create_web_server(root/'maze','maze',0))
            second=stack.enter_context(launcher.create_web_server(root/'maniac','maniac',first.server_port))
            self.assertNotEqual(first.server_port,second.server_port)
            for server in [first,second]:
                thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
                stack.callback(thread.join,2);stack.callback(server.shutdown)
            for ident,server in [('maze',first),('maniac',second)]:
                url=f'http://127.0.0.1:{server.server_port}/{ident}/'
                with urllib.request.urlopen(url) as response:
                    self.assertEqual(response.read().decode(),ident)
                    self.assertEqual(response.headers['Cache-Control'],'no-store')
                other='maze' if ident=='maniac' else 'maniac'
                with self.assertRaises(urllib.error.HTTPError) as error:
                    urllib.request.urlopen(f'http://127.0.0.1:{server.server_port}/{other}/')
                self.assertEqual(error.exception.code,404)

    def test_browser_gets_bound_game_url_and_can_be_disabled(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary:
            project=Path(temporary);web=project/'build/web-release';web.mkdir(parents=True)
            (web/'index.html').write_text('game')
            (project/'project.json').write_text(json.dumps(dict(id='game',title='Game',webPort=0)))
            for option,expected in [([],1),(['--no-browser'],0)]:
                with patch.object(sys,'argv',['run','--project',str(project),'--target','web',*option]), patch.object(launcher.LocalServer,'serve_forever'), patch.object(launcher.webbrowser,'open',return_value=True) as browser:
                    self.assertEqual(launcher.main(),0)
                    self.assertEqual(browser.call_count,expected)
                    if expected:
                        url=browser.call_args.args[0]
                        self.assertRegex(url,r'^http://127\.0\.0\.1:[1-9][0-9]*/game/$')

    def test_web_build_is_default_and_packaged_release_requires_explicit_option(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary:
            project=Path(temporary)
            for relative in ['build/web-release', 'dist/web']:
                directory=project/relative;directory.mkdir(parents=True)
                (directory/'index.html').write_text(relative)
            (project/'project.json').write_text(json.dumps(dict(id='game', title='Game', webPort=0)))
            real_create=launcher.create_web_server
            for option, relative in [([], 'build/web-release'), (['--release'], 'dist/web')]:
                with patch.object(sys,'argv',['run','--project',str(project),'--target','web','--no-browser',*option]), patch.object(launcher.LocalServer,'serve_forever'), patch.object(launcher,'create_web_server',wraps=real_create) as create:
                    self.assertEqual(launcher.main(), 0)
                    self.assertEqual(create.call_args.args[0], project/relative)

    def test_dos_command_uses_absolute_profile_and_mount_and_forwards_arguments(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary:
            project=Path(temporary);(project/'config').mkdir()
            (project/'config/dosbox.conf').write_text('[cpu]\ncycles=fixed 23880\n')
            directory=project/'build/dos32-release'
            command=launcher.dos_command(project,dict(executable='game.exe'),directory,['--size=320x200'],ROOT/'dependencies/dosbox-x/emulator.exe')
            self.assertIn(str(project/'config/dosbox.conf'),command)
            self.assertIn('mount c "'+str(directory)+'"',command)
            self.assertIn('game.exe --size=320x200',command)

    def test_dosbox_is_installed_from_lock_by_default(self):
        with patch.dict(launcher.os.environ,{},clear=True),patch.object(launcher,'install',return_value=ROOT/'dependencies/dosbox-x') as install:
            exe=launcher.resolve_dosbox()
            self.assertEqual(install.call_args.args[0],'dosbox-x')
            self.assertTrue(exe.is_absolute())
            self.assertEqual(exe.name,'dosbox-x.exe')

if __name__=='__main__':unittest.main()
