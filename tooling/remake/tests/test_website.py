"""Production shells omit QA; Debug retains actual diagnostic routes."""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from website import render

ROOT = Path(__file__).resolve().parents[3]

class WebsiteTests(unittest.TestCase):
    def test_release_and_debug_diagnostic_routes(self):
        with tempfile.TemporaryDirectory(dir=ROOT/'.downloads') as temporary:
            projects=[p for p in ROOT.glob('*-sdl3') if (p/'project.json').exists()]
            self.assertTrue(projects, 'No game projects to verify')
            for project in projects:
                name=project.name
                with self.subTest(project=name):
                    output=Path(temporary)/'shell.html'
                    render(project, output, 'Release')
                    release=output.read_text(encoding='utf-8')
                    for forbidden in ['URLSearchParams', '--selftest', '--reference', '--smoketest', '--pacetest', 'const tests', 'const test=']:
                        self.assertNotIn(forbidden, release)
                    self.assertEqual(release.count('{{{ SCRIPT }}}'), 1)
                    self.assertIn('Module.callMain(', release)
                    render(project, output, 'Debug')
                    debug=output.read_text(encoding='utf-8')
                    # Only games with diagnostic adapters expose URL test routes.
                    if '// #if GAME_DIAGNOSTICS' in (project/'web/game-adapter.js').read_text(encoding='utf-8'):
                        self.assertIn('URLSearchParams', debug)
                        self.assertIn('--reference', debug)
                        self.assertIn('--smoketest', debug)
                    self.assertNotIn('class="toolbar"', release)
                    self.assertNotIn('id="fullscreen"', release)
                    self.assertIn('function fitGameCanvas(', release)

if __name__ == '__main__':
    unittest.main()
