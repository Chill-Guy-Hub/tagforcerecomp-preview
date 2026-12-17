"""Run with python3 -m unittest discover -s tools/build -p test_spv2h.py."""
import os
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import spv2h


VALID = struct.pack("<5I", 0x07230203, 0x10000, 0, 1, 0)


class ShaderHeaderTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        shaders = self.root / "runtime" / "gpu" / "shaders"
        shaders.mkdir(parents=True)
        for name in ("a.vert", "b.frag"):
            (shaders / name).write_text("test", encoding="ascii")
        self.header = self.root / "gen" / "gpu_spv.h"

    @staticmethod
    def compiler_result(code=0, data=VALID):
        return subprocess.CompletedProcess("glslc", code, data, b"simulated error")

    @patch.object(spv2h, "find_glslc", return_value="glslc")
    @patch.object(spv2h.subprocess, "run")
    def test_generation_and_cache(self, run, find):
        run.return_value = self.compiler_result()
        self.assertTrue(spv2h.generate(self.root))
        data = self.header.read_bytes()
        self.assertIn(b"spv_a_vert", data)
        self.assertIn(b"spv_b_frag", data)
        self.assertTrue(data.endswith(spv2h.COMPLETE.encode("ascii")))
        self.assertFalse(spv2h.generate(self.root))
        self.assertEqual(run.call_count, 2)
        self.assertEqual(find.call_count, 1)

    @patch.object(spv2h, "find_glslc", return_value="glslc")
    @patch.object(spv2h.subprocess, "run")
    def test_recover_partial_header(self, run, _):
        run.return_value = self.compiler_result()
        self.header.parent.mkdir()
        self.header.write_text("#pragma once\n", encoding="ascii")
        self.assertTrue(spv2h.generate(self.root))
        self.assertTrue(self.header.read_bytes().endswith(spv2h.COMPLETE.encode("ascii")))

    @patch.object(spv2h, "find_glslc", return_value="glslc")
    @patch.object(spv2h.subprocess, "run")
    def test_failed_generation_preserves_previous_header(self, run, _):
        run.return_value = self.compiler_result()
        self.assertTrue(spv2h.generate(self.root))
        original = self.header.read_bytes()
        os.utime(self.header, (1, 1))
        for bad in (self.compiler_result(code=7), self.compiler_result(data=b"bad")):
            with self.subTest(bad=bad):
                run.side_effect = [self.compiler_result(), bad]
                with self.assertRaises(RuntimeError):
                    spv2h.generate(self.root)
                self.assertEqual(self.header.read_bytes(), original)
                self.assertFalse(list(self.header.parent.glob("*.tmp")))

    @patch.dict(os.environ, {"GLSLC": "custom-glslc"})
    @patch.object(spv2h.shutil, "which", return_value=None)
    def test_invalid_override(self, _):
        with self.assertRaisesRegex(RuntimeError, "GLSLC is not executable"):
            spv2h.find_glslc()

    @patch.dict(os.environ, {}, clear=True)
    @patch.object(spv2h.shutil, "which", return_value="/tools/glslc")
    def test_path_discovery(self, which):
        self.assertEqual(spv2h.find_glslc(), "/tools/glslc")
        which.assert_called_once_with("glslc")

    def test_missing_sources(self):
        for p in (self.root / "runtime" / "gpu" / "shaders").iterdir():
            p.unlink()
        with self.assertRaisesRegex(RuntimeError, "No shader sources"):
            spv2h.generate(self.root)


if __name__ == "__main__":
    unittest.main()
