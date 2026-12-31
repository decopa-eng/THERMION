"""Host-side failure boundary tests; actual C3 recovery exercised in qualification CI."""
import hashlib
import json
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import selected_build as driver

SOURCE = "a" * 40


class DriverTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.repo = self.root / "repo"
        self.repo.mkdir()
        self.git("init", "-q")
        self.git("config", "user.email", "test@example.invalid")
        self.git("config", "user.name", "Test")
        (self.repo / "input").mkdir()
        (self.repo / "input" / "first").write_bytes(b"committed")
        (self.repo / ".gitignore").write_text("untracked\n")
        self.git("add", ".")
        self.git("commit", "-qm", "initial")
        self.source = self.git("rev-parse", "HEAD").strip()

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.repo), *args], text=True)

    def test_exact_committed_export_ignores_worktree_extras(self):
        (self.repo / "input" / "untracked").write_bytes(b"ignored")
        (self.repo / "input" / "first").write_bytes(b"dirty")
        target = self.root / "stage"
        self.assertEqual(driver.stage_committed(self.repo, self.source, target, ("input",)), 1)
        self.assertEqual((target / "input/first").read_bytes(), b"committed")
        self.assertFalse((target / "input/untracked").exists())

    def test_source_refuses_dirty_or_wrong_commit(self):
        driver.verify_source(self.repo, self.source)
        with self.assertRaisesRegex(ValueError, "checkout differs"):
            driver.verify_source(self.repo, SOURCE)
        (self.repo / "input/first").write_text("dirty")
        with self.assertRaisesRegex(ValueError, "tracked checkout"):
            driver.verify_source(self.repo, self.source)

    def test_export_refuses_symlinks(self):
        (self.repo / "input" / "alias").symlink_to("first")
        self.git("add", ".")
        self.git("commit", "-qm", "symlink")
        with self.assertRaisesRegex(ValueError, "nonregular"):
            driver.stage_committed(self.repo, self.git("rev-parse", "HEAD").strip(),
                                   self.root / "staged", ("input",))

    def test_export_requires_all_inputs_and_refuses_existing(self):
        with self.assertRaisesRegex(ValueError, "missing staged input"):
            driver.stage_committed(self.repo, self.source, self.root / "staged", ("input", "missing"))
        existing = self.root / "existing"
        existing.mkdir()
        with self.assertRaises(FileExistsError):
            driver.stage_committed(self.repo, self.source, existing, ("input",))

    def test_workspace_no_overwrite_checkout_or_symlink(self):
        p = self.root / "new"
        self.assertEqual(driver.new_workspace(self.repo, p), p)
        with self.assertRaises(FileExistsError):
            driver.new_workspace(self.repo, p)
        with self.assertRaises(ValueError):
            driver.new_workspace(self.repo, self.repo / "generated")
        alias = self.root / "alias"
        alias.symlink_to(p, target_is_directory=True)
        with self.assertRaises(OSError):
            driver.new_workspace(self.repo, alias / "new")

    def test_workspace_mount_syntax_refused(self):
        for p in (Path("relative"), self.root / "comma,path", self.root / "a/../new"):
            with self.subTest(p=p):
                with self.assertRaises(ValueError):
                    driver.new_workspace(self.repo, p)

    def test_docker_network_and_no_pull(self):
        args = driver.docker_command(self.root, self.source, driver.SELECTED, "2")
        self.assertIn("--pull=never", args)
        self.assertEqual(args[args.index("--network")+1], "none")
        self.assertEqual(args[args.index("-w")+1], "/work/" + driver.PROJECT.as_posix())
        self.assertIn(driver.IMAGE, args)
        self.assertEqual(args[:2], list(driver.DOCKER))
        self.assertNotIn("--privileged", args)
        for script in (driver.FIXTURE, driver.SELECTED, driver.BRIDGE):
            self.assertEqual(driver.docker_command(self.root, self.source, script)[5:7], ["--network", "none"])
        self.assertIn("bridge", driver.docker_command(self.root, self.source, driver.FIXTURE_CONFIGURE, online=True))

    def test_cache_wrong_lock_and_symlink_rejected(self):
        p = self.root / "cache"
        p.mkdir()
        (p / "dependencies.lock").write_bytes(b"wrong")
        with self.assertRaisesRegex(ValueError, "lock identity"):
            driver.cache_identity(p)
        (p / "dependencies.lock").unlink()
        (p / "dependencies.lock").symlink_to(self.repo / "input/first")
        with self.assertRaises(OSError):
            driver.cache_identity(p)

    def test_wrong_cache_tree_and_extra_component_rejected(self):
        p = self.root / "cache"
        c = p / driver.COMPONENT
        c.mkdir(parents=True)
        lock = b"synthetic lock"
        (p / "dependencies.lock").write_bytes(lock)
        (c / "file").write_bytes(b"wrong")
        with patch.object(driver, "LOCK_SHA", hashlib.sha256(lock).hexdigest()):
            with self.assertRaisesRegex(ValueError, "tree identity"):
                driver.cache_identity(p)
            (c.parent / "unadmitted").mkdir()
            with self.assertRaisesRegex(ValueError, "unexpected managed component"):
                driver.cache_identity(p)

    def publication_fixture(self):
        selected = self.root / "selected"
        p = selected / driver.PROJECT / "build"
        p.mkdir(parents=True)
        raw = b"synthetic archive bytes; not firmware"
        (p / driver.ARCHIVE).write_bytes(raw)
        h = hashlib.sha256(raw).hexdigest()
        (selected / "selected-link.log").write_text("THERMION_SELECTED_QUARANTINE_ANCHORED_VERIFY " +
            json.dumps(dict(source_commit=SOURCE, archive_sha256=h, canonical_encoding_verified=True,
                            expected_identity_verified=True, physical_operation_authorized=False,
                            release_authorized=False)) + "\n")
        return selected, raw, h

    def test_publication_exclusive_and_matches_bytes(self):
        selected, raw, digest = self.publication_fixture()
        out = self.root / "output.zip"
        self.assertTrue(driver.publish_recovery(selected, out, SOURCE, digest)["local_publication_verified"])
        self.assertEqual(out.read_bytes(), raw)
        with self.assertRaises(FileExistsError):
            driver.publish_recovery(selected, out, SOURCE, digest)

    def test_wrong_anchor_or_mutation_no_publication(self):
        selected, _, digest = self.publication_fixture()
        out = self.root / "output.zip"
        for source, h in (("b"*40, digest), (SOURCE, "0"*64), ("bad", digest)):
            with self.assertRaises(ValueError):
                driver.publish_recovery(selected, out, source, h)
            self.assertFalse(out.exists())
        (selected / driver.PROJECT / "build" / driver.ARCHIVE).write_bytes(b"mutated")
        with self.assertRaisesRegex(ValueError, "archive differs"):
            driver.publish_recovery(selected, out, SOURCE, digest)
        self.assertFalse(out.exists())


if __name__ == "__main__":
    unittest.main()
