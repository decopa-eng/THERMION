import hashlib
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import verify_signed_image as signed
from test_esp_image import fixture


def manifest(image, generation=7):
    return (f"THERMION-OFFLINE-IMAGE-V1\ntarget=esp32c3\nkind=single-image-fixture\n"
            f"generation={generation}\nsize={len(image)}\n"
            f"sha256={hashlib.sha256(image).hexdigest()}\n").encode("ascii")


class SignedImageTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory()
        cls.addClassCleanup(cls.directory.cleanup)
        cls.root = Path(cls.directory.name)
        cls.keys = []
        for n in range(2):
            private = cls.root / f"private{n}.pem"
            subprocess.run([signed.OPENSSL, "genpkey", "-algorithm", "ED25519",
                            "-out", str(private)], check=True, capture_output=True)
            public = subprocess.check_output([signed.OPENSSL, "pkey", "-in", str(private),
                                              "-pubout", "-outform", "DER"])
            cls.keys.append((private, public, hashlib.sha256(public).hexdigest()))
        cls.image = fixture()
        cls.manifest = manifest(cls.image)
        cls.signature = cls.sign(cls.manifest)

    @classmethod
    def sign(cls, data, key=0):
        msg = cls.root / "message"
        msg.write_bytes(data)
        return subprocess.check_output([signed.OPENSSL, "pkeyutl", "-sign", "-rawin",
                                        "-inkey", str(cls.keys[key][0]), "-in", str(msg)])

    def verify(self, **changes):
        inputs = dict(manifest=self.manifest, signature=self.signature,
                      public_key=self.keys[0][1], trusted_key_sha256=self.keys[0][2],
                      expected_generation=7, image=self.image)
        inputs.update(changes)
        result = signed.verify_signed_image(**inputs)
        self.assertIs(result.write_authorized, False)
        return result

    def test_real_signature(self):
        self.assertEqual(self.verify(), signed.SignedResult("signed_fixture_matches", True, True, True))

    def test_signature_bit_flip(self):
        sig = bytes([self.signature[0]^1])+self.signature[1:]
        self.assertEqual(self.verify(signature=sig).status, "signature_mismatch")

    def test_wrong_signer_with_same_manifest(self):
        self.assertEqual(self.verify(signature=self.sign(self.manifest, 1)).status, "signature_mismatch")

    def test_key_substitution(self):
        self.assertEqual(self.verify(public_key=self.keys[1][1],
                                     signature=self.sign(self.manifest, 1)).status, "untrusted_key")

    def test_second_independently_trusted_key(self):
        self.assertEqual(self.verify(public_key=self.keys[1][1], trusted_key_sha256=self.keys[1][2],
                                     signature=self.sign(self.manifest, 1)).status, "signed_fixture_matches")

    def test_manifest_mutation(self):
        changed = self.manifest[:-2]+(b"0" if self.manifest[-2:-1]!=b"0" else b"1")+b"\n"
        self.assertEqual(self.verify(manifest=changed).status, "signature_mismatch")

    def test_malformed_signed_manifest(self):
        for changed in (self.manifest+b"extra=1\n", self.manifest.replace(b"generation=7", b"generation=07"),
                        self.manifest.replace(b"esp32c3", b"esp32"), self.manifest.replace(b"\n", b"\r\n"),
                        self.manifest.replace(b"kind=single-image-fixture", b"kind=product")):
            with self.subTest(changed=changed):
                self.assertEqual(self.verify(manifest=changed, signature=self.sign(changed)).status,
                                 "invalid_manifest")

    def test_generation_binding(self):
        self.assertEqual(self.verify(expected_generation=8).status, "generation_mismatch")
        changed = manifest(self.image, signed.MAX_GENERATION)
        self.assertEqual(self.verify(manifest=changed, signature=self.sign(changed),
                                     expected_generation=signed.MAX_GENERATION).status, "signed_fixture_matches")

    def test_artifact_mismatch(self):
        for image in (self.image[:-1], self.image[:-1]+bytes([self.image[-1]^1]), self.image+b"x"):
            result = self.verify(image=image)
            self.assertEqual(result, signed.SignedResult("artifact_mismatch", True))

    def test_signed_but_not_supported_image(self):
        for image in (b"abc", fixture(appended=False), self.image+b"extension"):
            data = manifest(image)
            self.assertEqual(self.verify(image=image, manifest=data, signature=self.sign(data)),
                             signed.SignedResult("unsupported_structure", True, True))

    def test_invalid_key_encoding(self):
        key = b"x"*44
        self.assertEqual(self.verify(public_key=key, trusted_key_sha256=hashlib.sha256(key).hexdigest()).status,
                         "invalid_input")

    def test_invalid_inputs(self):
        for changes in ({"signature":b""}, {"manifest":b"x"*257}, {"image":bytearray(self.image)},
                        {"public_key":self.keys[0][1]+b"x"}, {"image":b""}):
            self.assertEqual(self.verify(**changes).status, "invalid_input")

    def test_invalid_trust_context(self):
        for changes in ({"expected_generation":0}, {"expected_generation":True},
                        {"expected_generation":signed.MAX_GENERATION+1}, {"trusted_key_sha256":"bad"}):
            self.assertEqual(self.verify(**changes).status, "invalid_trust_context")

    def test_verifier_unavailable(self):
        with patch.object(signed, "OPENSSL", "/nonexistent/openssl"):
            self.assertEqual(self.verify().status, "verifier_unavailable")
        with patch.object(signed.subprocess, "run", side_effect=subprocess.TimeoutExpired("openssl", 10)):
            self.assertEqual(self.verify().status, "verifier_unavailable")

    def test_untrusted_input_never_invokes_verifier(self):
        with patch.object(signed, "_signature_matches", side_effect=AssertionError("unexpected invocation")):
            self.assertEqual(self.verify(trusted_key_sha256="0"*64).status, "untrusted_key")
            self.assertEqual(self.verify(manifest=b"bad").status, "invalid_manifest")


if __name__ == "__main__":
    unittest.main()
