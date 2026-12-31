"""Host comparator tests; no claim that synthetic bytes are firmware."""
import contextlib
import io
import json
from pathlib import Path
import tempfile
import unittest
from selected_reproducibility import IMAGE, SDK, EPOCH, PROJECT, OUTPUTS, compare, evidence, source_tree

SOURCE = "a" * 40


class CleanComparison(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.roots = [Path(self.temp.name) / str(i) for i in (1, 2)]
        for i, root in enumerate(self.roots, 1):
            project = root / PROJECT
            project.mkdir(parents=True)
            (project / "sdkconfig").write_text("CONFIG_APP_REPRODUCIBLE_BUILD=y\n")
            for name, rel in OUTPUTS.items():
                p = project / "build" / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(name.encode())
            row = dict(attempt=i, source_commit=SOURCE, sdk_commit=SDK, sdk_image=IMAGE,
                       source_date_epoch=EPOCH, timezone="UTC", locale="C.UTF-8",
                       work_path="/work/" + PROJECT.as_posix(), clean_build=True,
                       staged_inputs={"files": 1, "sha256": "b"*64}, compiler={"bytes": 1, "sha256": "c"*64},
                       dependency_lock={"bytes": 1, "sha256": "d"*64},
                       sdkconfig=evidence(project / "sdkconfig"), reproducible_config_enabled=True,
                       compile_time_enabled=False)
            row["outputs"] = {name: evidence(project / "build" / rel) for name, rel in OUTPUTS.items()}
            (root / "selected-repro-result.json").write_text(json.dumps(row))

    def update(self, i, f):
        p = self.roots[i] / "selected-repro-result.json"
        row = json.loads(p.read_text())
        f(row)
        p.write_text(json.dumps(row))

    def check(self):
        with contextlib.redirect_stdout(io.StringIO()):
            return compare(*self.roots, SOURCE)

    def test_matching_bytes(self):
        self.assertTrue(self.check()["all_outputs_equal"])

    def test_each_divergent_actual_output(self):
        for name, relative in OUTPUTS.items():
            with self.subTest(name=name):
                p = self.roots[1] / PROJECT / "build" / relative
                original = p.read_bytes()
                p.write_bytes(original + b"changed")
                self.update(1, lambda row: row["outputs"].update({name: evidence(p)}))
                with self.assertRaisesRegex(ValueError, "outputs diverged: " + name):
                    self.check()
                p.write_bytes(original)
                self.update(1, lambda row: row["outputs"].update({name: evidence(p)}))

    def test_post_snapshot_mutation(self):
        (self.roots[1] / PROJECT / "build" / OUTPUTS["app"]).write_bytes(b"changed")
        with self.assertRaisesRegex(ValueError, "output changed"):
            self.check()

    def test_context_mismatch(self):
        self.update(1, lambda row: row.update(staged_inputs={"files": 2, "sha256": "e"*64}))
        with self.assertRaisesRegex(ValueError, "context differs"):
            self.check()

    def test_wrong_attempt_or_source(self):
        self.update(1, lambda row: row.update(attempt=1))
        with self.assertRaisesRegex(ValueError, "invalid comparison context"):
            self.check()
        self.update(1, lambda row: row.update(attempt=2, source_commit="f"*40))
        with self.assertRaisesRegex(ValueError, "invalid comparison context"):
            self.check()

    def test_config_drift(self):
        (self.roots[1] / PROJECT / "sdkconfig").write_text("changed")
        with self.assertRaisesRegex(ValueError, "config changed"):
            self.check()

    def test_same_directory(self):
        with self.assertRaisesRegex(ValueError, "same build directory"):
            compare(self.roots[0], self.roots[0], SOURCE)

    def test_staged_input_tree_symlink_refused(self):
        (self.roots[0] / "firmware" / "alias").symlink_to(self.roots[0] / PROJECT)
        with self.assertRaisesRegex(ValueError, "symlink in staged inputs"):
            source_tree(self.roots[0])


if __name__ == "__main__":
    unittest.main()
