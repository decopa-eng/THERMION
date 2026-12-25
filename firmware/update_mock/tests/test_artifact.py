import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import verify_artifact as artifact

ABC = "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
MILLION_A = "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0"


class ArtifactTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.path = Path(self.temp.name) / "fixture.bin"
        self.path.write_bytes(b"abc")

    def test_known_vector(self):
        self.assertEqual(artifact.verify_artifact(self.path, 3, ABC),
                         artifact.Result("bytes_match", 3))

    def test_million_byte_known_vector(self):
        self.path.write_bytes(b"a" * 1_000_000)
        self.assertEqual(artifact.verify_artifact(self.path, 1_000_000, MILLION_A),
                         artifact.Result("bytes_match", 1_000_000))

    def test_chunk_boundaries(self):
        for n in (1, artifact.CHUNK_BYTES-1, artifact.CHUNK_BYTES,
                  artifact.CHUNK_BYTES+1, 2*artifact.CHUNK_BYTES+1):
            with self.subTest(n=n):
                data = (bytes(range(256)) * ((n+255)//256))[:n]
                self.path.write_bytes(data)
                self.assertEqual(artifact.verify_artifact(self.path, n, hashlib.sha256(data).hexdigest()),
                                 artifact.Result("bytes_match", n))

    def test_same_size_mutation(self):
        self.path.write_bytes(b"abd")
        self.assertEqual(artifact.verify_artifact(self.path, 3, ABC),
                         artifact.Result("digest_mismatch", 3))

    def test_wrong_digest(self):
        self.assertEqual(artifact.verify_artifact(self.path, 3, "0"*64).status,
                         "digest_mismatch")

    def test_wrong_size(self):
        for n in (1, 2, 4, artifact.MAX_SIZE):
            with self.subTest(n=n):
                self.assertEqual(artifact.verify_artifact(self.path, n, ABC),
                                 artifact.Result("size_mismatch"))

    def test_empty_file(self):
        self.path.write_bytes(b"")
        self.assertEqual(artifact.verify_artifact(self.path, 1, ABC).status, "size_mismatch")

    def test_invalid_expectation_without_open(self):
        with patch.object(artifact.os, "open", side_effect=AssertionError("unexpected open")):
            for n in (0, -1, True, 3.0, artifact.MAX_SIZE+1):
                self.assertEqual(artifact.verify_artifact(self.path, n, ABC).status,
                                 "invalid_expectation")
            for digest in ("", ABC.upper(), ABC+" ", ABC[:-1], "g"*64, None):
                self.assertEqual(artifact.verify_artifact(self.path, 3, digest).status,
                                 "invalid_expectation")

    def test_missing(self):
        self.path.unlink()
        self.assertEqual(artifact.verify_artifact(self.path, 3, ABC).status, "io_unavailable")

    def test_directory(self):
        self.assertEqual(artifact.verify_artifact(self.path.parent, 3, ABC).status, "not_regular")

    def test_symlink(self):
        link = self.path.with_name("link")
        try:
            link.symlink_to(self.path)
        except (OSError, NotImplementedError):
            self.skipTest("symlink creation unavailable")
        self.assertEqual(artifact.verify_artifact(link, 3, ABC).status, "not_regular")

    @unittest.skipUnless(hasattr(os, "mkfifo"), "FIFO unavailable")
    def test_fifo_not_opened(self):
        fifo = self.path.with_name("fifo")
        os.mkfifo(fifo)
        with patch.object(artifact.os, "open", side_effect=AssertionError("unexpected open")):
            self.assertEqual(artifact.verify_artifact(fifo, 3, ABC).status, "not_regular")

    def test_read_error(self):
        with patch.object(artifact.os, "read", side_effect=OSError("fixture")):
            self.assertEqual(artifact.verify_artifact(self.path, 3, ABC).status, "io_unavailable")

    def test_close_error_invalidates_success_and_digest_failure(self):
        real_close = os.close
        for expected in (ABC, "0"*64):
            with self.subTest(expected=expected):
                def fail_close(fd):
                    real_close(fd)
                    raise OSError("fixture close failure")
                with patch.object(artifact.os, "close", side_effect=fail_close) as close:
                    self.assertEqual(artifact.verify_artifact(self.path, 3, expected),
                                     artifact.Result("io_unavailable", 3))
                    close.assert_called_once()

    def test_close_error_after_read_failure(self):
        real_close = os.close
        def fail_close(fd):
            real_close(fd)
            raise InterruptedError("fixture close failure")
        with patch.object(artifact.os, "read", side_effect=[b"a", OSError("fixture read")]):
            with patch.object(artifact.os, "close", side_effect=fail_close) as close:
                self.assertEqual(artifact.verify_artifact(self.path, 3, ABC),
                                 artifact.Result("io_unavailable", 1))
                close.assert_called_once()

    def test_early_eof(self):
        with patch.object(artifact.os, "read", return_value=b""):
            self.assertEqual(artifact.verify_artifact(self.path, 3, ABC).status, "file_changed")

    def test_extra_byte(self):
        with patch.object(artifact.os, "read", side_effect=[b"abc", b"d"]):
            self.assertEqual(artifact.verify_artifact(self.path, 3, ABC),
                             artifact.Result("file_changed", 3))

    def test_actual_growth_during_read(self):
        real_read = os.read
        def grow(fd, size):
            with self.path.open("ab") as f:
                f.write(b"d")
            return real_read(fd, size)
        with patch.object(artifact.os, "read", side_effect=grow):
            self.assertEqual(artifact.verify_artifact(self.path, 3, ABC).status, "file_changed")

    def test_metadata_change_after_read(self):
        real_read = os.read
        def change(fd, size):
            data = real_read(fd, size)
            if not data:
                s = self.path.stat()
                os.utime(self.path, ns=(s.st_atime_ns, s.st_mtime_ns+10_000_000_000))
            return data
        with patch.object(artifact.os, "read", side_effect=change):
            self.assertEqual(artifact.verify_artifact(self.path, 3, ABC).status, "file_changed")

    def test_path_replacement_during_read(self):
        real_read = os.read
        replacement = self.path.with_name("replacement")
        replacement.write_bytes(b"abc")
        def replace(fd, size):
            data = real_read(fd, size)
            if not data:
                os.replace(replacement, self.path)
            return data
        with patch.object(artifact.os, "read", side_effect=replace):
            result = artifact.verify_artifact(self.path, 3, ABC)
        # Some OSes prohibit replacing open files; either outcome is fail-closed.
        self.assertIn(result.status, ("file_changed", "io_unavailable"))

    def test_bounded_reads(self):
        self.path.write_bytes(b"a"*1_000_000)
        real_read = os.read
        requested = []
        def read(fd, size):
            requested.append(size)
            return real_read(fd, size)
        with patch.object(artifact.os, "read", side_effect=read):
            self.assertEqual(artifact.verify_artifact(self.path, 1_000_000, MILLION_A).status,
                             "bytes_match")
        self.assertLessEqual(max(requested), artifact.CHUNK_BYTES)
        self.assertEqual(requested[-1], 1)

    def test_cli_no_authority(self):
        for digest, code, status in ((ABC, 0, "bytes_match"), ("0"*64, 1, "digest_mismatch")):
            p = subprocess.run([sys.executable, str(Path(artifact.__file__)), str(self.path),
                                "--size", "3", "--sha256", digest],
                               capture_output=True, text=True, check=False)
            self.assertEqual(p.returncode, code)
            result = json.loads(p.stdout)
            self.assertEqual(result["scope"], artifact.SCOPE)
            self.assertEqual(result["status"], status)
            self.assertIs(result["authenticated"], False)
            self.assertIs(result["write_authorized"], False)


if __name__ == "__main__":
    unittest.main()
