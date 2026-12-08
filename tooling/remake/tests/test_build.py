"""Invalid combined configurations fail before any toolchain work."""
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import build

class BuildArgumentsTests(unittest.TestCase):
    def test_dos_debug_is_rejected_for_explicit_and_default_targets(self):
        for options in [[], ['--target', 'all'], ['--target', 'dos32']]:
            with self.subTest(options=options), patch.object(sys, 'argv', ['build', '--config', 'Debug', *options]), patch.object(build, 'build') as compile_game:
                with self.assertRaises(SystemExit) as result:
                    build.main()
                self.assertEqual(result.exception.code, 2)
                compile_game.assert_not_called()

if __name__ == '__main__':
    unittest.main()
