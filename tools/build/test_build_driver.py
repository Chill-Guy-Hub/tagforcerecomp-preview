"""Verify target selection and failure propagation without a toolchain."""
import contextlib
import io
import unittest
from unittest.mock import patch
import subprocess

import build


class BuildDriverTests(unittest.TestCase):
    def test_supported_presets(self):
        for target, host, expected in (
            ("native", "Linux", "linux-elf"),
            ("elf", "Linux", "linux-elf"),
            ("native", "Windows", "windows-ucrt"),
            ("exe", "Linux", "windows-cross"),
            ("exe", "Darwin", "windows-cross"),
            ("exe", "Windows", "windows-ucrt"),
            ("checks", "Linux", "host-checks"),
            ("checks", "Windows", "host-checks"),
            ("checks", "Darwin", "host-checks"),
        ):
            with self.subTest(target=target, host=host):
                self.assertEqual(build.select_preset(target, host), expected)

    @patch.object(build.subprocess, "run")
    def test_unimplemented_targets_do_not_start_compiler(self, run):
        with patch.object(build.platform, "system", return_value="Linux"):
            for target in ("wasm", "macho"):
                with self.subTest(target=target), contextlib.redirect_stderr(io.StringIO()):
                    self.assertEqual(build.main([target]), 1)
        run.assert_not_called()

    @patch.object(build.shutil, "which", return_value=None)
    @patch.object(build.subprocess, "run")
    def test_missing_tools(self, run, _):
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(build.main(["checks"]), 1)
        run.assert_not_called()

    @patch.object(build.shutil, "which", return_value="tool")
    @patch.object(build.subprocess, "run")
    def test_checks_sequence(self, run, _):
        run.return_value = subprocess.CompletedProcess("tool", 0)
        self.assertEqual(build.main(["checks", "-j", "3", "-D", "KEY=VALUE"]), 0)
        self.assertEqual([call.args[0] for call in run.call_args_list], [
            ["cmake", "--preset", "host-checks", "-DKEY=VALUE"],
            ["cmake", "--build", "--preset", "host-checks", "--parallel", "3"],
            ["ctest", "--preset", "host-checks"],
        ])
        self.assertTrue(all(call.kwargs["cwd"] == build.ROOT for call in run.call_args_list))

    @patch.object(build.shutil, "which", return_value="tool")
    @patch.object(build.subprocess, "run")
    def test_failure_stops_sequence(self, run, _):
        run.side_effect = [
            subprocess.CompletedProcess("configure", 0),
            subprocess.CompletedProcess("compile", 7),
        ]
        self.assertEqual(build.main(["checks"]), 7)
        self.assertEqual(run.call_count, 2)

    @patch.object(build.shutil, "which", return_value="tool")
    @patch.object(build.subprocess, "run")
    def test_configure_only(self, run, _):
        run.return_value = subprocess.CompletedProcess("configure", 0)
        self.assertEqual(build.main(["checks", "--configure-only"]), 0)
        run.assert_called_once()

    @patch.object(build.shutil, "which", return_value="tool")
    @patch.object(build.subprocess, "run")
    def test_runtime_success_requires_output(self, run, _):
        run.return_value = subprocess.CompletedProcess("tool", 0)
        with patch.object(build.platform, "system", return_value="Linux"), \
             patch.object(build.Path, "is_file", return_value=False), \
             contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(build.main(["exe"]), 1)


if __name__ == "__main__":
    unittest.main()
