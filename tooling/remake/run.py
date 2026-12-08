"""Run built games with a project-isolated web origin and pinned DOSBox-X."""
import argparse
from functools import partial
import http.server
import json
import os
from pathlib import Path
import socket
import subprocess
from urllib.parse import urlsplit
import webbrowser
from bootstrap import ROOT, install

class LocalServer(http.server.ThreadingHTTPServer):
    allow_reuse_address = False
    daemon_threads = True
    def server_bind(self):
        if hasattr(socket, 'SO_EXCLUSIVEADDRUSE'):
            self.socket.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
        super().server_bind()

class GameHandler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, game_id, **kwargs):
        self.game_prefix = '/' + game_id + '/'
        super().__init__(*args, **kwargs)
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()
    def route(self):
        parsed = urlsplit(self.path)
        if parsed.path == '/':
            self.send_response(302)
            self.send_header('Location', self.game_prefix)
            self.end_headers()
            return False
        if not parsed.path.startswith(self.game_prefix):
            self.send_error(404, 'This server belongs to another game')
            return False
        self.path = '/' + parsed.path[len(self.game_prefix):]
        if parsed.query: self.path += '?' + parsed.query
        return True
    def do_GET(self):
        if self.route(): super().do_GET()
    def do_HEAD(self):
        if self.route(): super().do_HEAD()

def create_web_server(directory, game_id, port):
    handler = partial(GameHandler, directory=str(directory), game_id=game_id)
    try:
        server = LocalServer(('127.0.0.1', port), handler)
    except OSError as error:
        if error.errno not in (48, 98, 10048, 10013) and getattr(error, 'winerror', None) not in (10048, 10013):
            raise
        server = LocalServer(('127.0.0.1', 0), handler)
        print(f'Port {port} is busy; selected {server.server_port}.', flush=True)
    return server

def resolve_dosbox():
    override = os.environ.get('DOSBOX_X')
    if override:
        exe = Path(override).expanduser().resolve()
        if not exe.is_file(): raise FileNotFoundError('DOSBOX_X does not exist: ' + str(exe))
        return exe
    lock = json.loads((ROOT / 'dependencies.lock.json').read_text())
    directory = install('dosbox-x', lock)
    return directory / lock['packages']['dosbox-x']['executable']

def dos_command(project, cfg, directory, arguments, dosbox):
    profile = project / 'config/dosbox.conf'
    if not profile.is_file(): raise FileNotFoundError(profile)
    command = subprocess.list2cmdline([cfg['executable'], *arguments])
    return [str(dosbox), '-conf', str(profile), '-noconsole', '-c', 'mount c "' + str(directory) + '"',
            '-c', 'c:', '-c', command, '-c', 'exit']

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, required=True)
    parser.add_argument('--target', choices=['windows','dos','web'], required=True)
    parser.add_argument('--arch', choices=['x86','x64'], default='x64')
    parser.add_argument('--port', type=int, help='Preferred web port; a busy port selects a free one')
    parser.add_argument('--no-browser', action='store_true', help='Serve without opening the default browser')
    parser.add_argument('--release', action='store_true', help='Serve the packaged web release instead of the current build')
    parser.add_argument('--wait', action='store_true', help='Wait for the Windows game and return its exit code')
    args, remaining = parser.parse_known_args()
    if args.port is not None and not 0 <= args.port <= 65535: parser.error('port must be 0..65535')
    project = args.project.resolve()
    cfg = json.loads((project / 'project.json').read_text(encoding='utf-8'))
    platform = {'windows':'windows-' + args.arch, 'dos':'dos32', 'web':'web'}[args.target]
    directory = project / 'build' / (platform + '-release')
    if args.target == 'web':
        directory = project / ('dist/web' if args.release else 'build/web-release')
        if not (directory / 'index.html').exists():
            parser.error('Run package.bat first' if args.release else 'Run build.bat --target web first')
        preferred = args.port if args.port is not None else cfg.get('webPort', 8000)
        with create_web_server(directory, cfg['id'], preferred) as server:
            url = f'http://127.0.0.1:{server.server_port}/{cfg["id"]}/'
            print(f'{cfg["title"]}: {url} (Ctrl+C stops the server)', flush=True)
            if not args.no_browser:
                # Binding succeeded before opening the browser; never open an
                # unrelated server already occupying the requested port.
                if not webbrowser.open(url): print('Open the URL above in your browser.', flush=True)
            try: server.serve_forever()
            except KeyboardInterrupt: pass
        return 0
    exe = directory / cfg['executable']
    if not exe.exists(): parser.error('Run build.bat --target ' + platform + ' first')
    if args.target == 'windows':
        process = subprocess.Popen([str(exe), *remaining], cwd=directory)
        return process.wait() if args.wait else 0
    dosbox = resolve_dosbox()
    print('DOSBox-X:', dosbox, '\nProfile:', project / 'config/dosbox.conf', flush=True)
    return subprocess.call(dos_command(project, cfg, directory, remaining, dosbox), cwd=directory)

if __name__ == '__main__': raise SystemExit(main())
