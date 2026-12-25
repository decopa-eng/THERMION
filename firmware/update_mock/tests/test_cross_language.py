"""Test-only orchestration; no production trust bridge or operational permission."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from test_esp_image import fixture
from test_signed_image import manifest
import verify_signed_image as signed


class CrossLanguageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.probe = Path(os.environ["THM_UPDATE_CHAIN"])
        if not cls.probe.is_file():
            raise RuntimeError("missing compiled fixture probe")
        cls.temp = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.temp.cleanup)
        cls.root = Path(cls.temp.name)
        cls.key = cls.root / "test-only.pem"
        subprocess.run([signed.OPENSSL, "genpkey", "-algorithm", "ED25519",
                        "-out", str(cls.key)], check=True, capture_output=True)
        cls.public = subprocess.check_output([signed.OPENSSL, "pkey", "-in",
                                              str(cls.key), "-pubout", "-outform", "DER"])
        cls.fingerprint = hashlib.sha256(cls.public).hexdigest()

    def sign(self, data):
        path = self.root / "manifest"
        path.write_bytes(data)
        return subprocess.check_output([signed.OPENSSL, "pkeyutl", "-sign",
                                        "-rawin", "-inkey", str(self.key), "-in", str(path)])

    def run_probe(self, generation, size, digest, scenario):
        p = subprocess.run([str(self.probe), str(generation), str(size), digest, scenario],
                           capture_output=True, text=True, timeout=10, check=False)
        result = json.loads(p.stdout)
        self.assertEqual(result["scope"], "CROSS_LANGUAGE_TEST_ONLY")
        self.assertIs(result["write_authorized"], False)
        return p.returncode, result["status"]

    def verify_and_probe(self, image, scenario="normal", generation=7, tamper=False):
        data = manifest(image, generation)
        signature = self.sign(data)
        if tamper:
            signature = bytes([signature[0]^1])+signature[1:]
        result = signed.verify_signed_image(data, signature, self.public,
                                            self.fingerprint, generation, image)
        self.assertIs(result.write_authorized, False)
        if result.status != "signed_fixture_matches":
            return None, result.status
        # Hash the exact immutable bytes that just passed verification.
        return self.run_probe(generation, len(image), hashlib.sha256(image).hexdigest(), scenario)

    def test_actual_signed_chain(self):
        self.assertEqual(self.verify_and_probe(fixture()), (0, "candidate_running_observed"))

    def test_different_valid_signed_bytes(self):
        self.assertEqual(self.verify_and_probe(fixture((b"abce",))), (1, "identity_mismatch"))

    def test_different_valid_generation(self):
        self.assertEqual(self.verify_and_probe(fixture(), generation=8), (1, "identity_mismatch"))

    def test_bad_signature_stops_before_probe(self):
        from unittest.mock import patch
        with patch.object(self, "run_probe", side_effect=AssertionError("probe invoked")):
            self.assertEqual(self.verify_and_probe(fixture(), tamper=True), (None, "signature_mismatch"))

    def test_maintenance_rejection(self):
        for scenario in ("stale", "expired"):
            self.assertEqual(self.verify_and_probe(fixture(), scenario), (1, "maintenance_rejected"))

    def test_revocation_and_interruption(self):
        for scenario in ("revoked", "interrupt"):
            self.assertEqual(self.verify_and_probe(fixture(), scenario), (0, "prior_running_observed"))

    def test_conflict(self):
        self.assertEqual(self.verify_and_probe(fixture(), "conflict"), (0, "record_conflict"))

    def test_probe_strict_input(self):
        d = hashlib.sha256(fixture()).hexdigest()
        for generation, size, digest, scenario in (
                ("07", 80, d, "normal"), ("7x", 80, d, "normal"),
                (7, 0, d, "normal"), (7, 80, d.upper(), "normal"),
                (7, 80, d[:-1], "normal"), (7, 80, d, "unknown")):
            self.assertEqual(self.run_probe(generation, size, digest, scenario), (1, "invalid_input"))


if __name__ == "__main__":
    unittest.main()
