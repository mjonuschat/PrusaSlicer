import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).with_name("release_info.py")


class ReleaseInfoTests(unittest.TestCase):
    def test_upstream_tags_and_release_relevant_paths(self):
        with tempfile.TemporaryDirectory() as directory:
            repo = Path(directory)

            def git(*args, input=None):
                return subprocess.run(
                    ["git", "-C", str(repo), *args], input=input, text=True,
                    capture_output=True, check=True,
                    env={"PATH": os.environ["PATH"],
                         "GIT_AUTHOR_NAME": "Test", "GIT_AUTHOR_EMAIL": "test@example.com",
                         "GIT_COMMITTER_NAME": "Test", "GIT_COMMITTER_EMAIL": "test@example.com"},
                ).stdout.strip()

            git("init", "-q")
            tree = git("mktree", input="")
            upstream = git("commit-tree", tree, input="upstream\n")
            release = git("commit-tree", tree, "-p", upstream, input="release\n")
            git("update-ref", "refs/heads/boss", upstream)
            git("tag", "version_3.0.0-beta1", upstream)
            git("tag", "version_3.0.0-beta1+boss", release)
            (repo / "version.inc").write_text('set(SLIC3R_VERSION "3.0.0-beta1")\n')

            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("latest_version_tag: version_3.0.0-beta1\n", output)
            self.assertIn("upstream_rebase_needed: no\n", output)

            git("update-ref", "refs/heads/boss", release)
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("closest_version_tag: version_3.0.0-beta1\n", output)

            git("update-ref", "refs/heads/boss", upstream)
            git("tag", "version_3.0.0-beta2", release)
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("latest_version_tag: version_3.0.0-beta2\n", output)
            self.assertIn("upstream_rebase_needed: yes\n", output)

            git("tag", "version_3.0.0", release)
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("latest_version_tag: version_3.0.0\n", output)

            notes = git("commit-tree", tree, input="notes\n")
            notes = git("commit-tree", tree, "-p", notes, input="more notes\n")
            git("update-ref", "refs/heads/release-notes", notes)
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("orphan=yes", output)

            (repo / "version.inc").unlink()
            (repo / "resources").mkdir()
            (repo / "resources" / "é.txt").write_text("test")
            git("add", "resources/é.txt")
            git("config", "core.quotePath", "true")
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("release_relevant_dirty: yes\n", output)

            git("rm", "-f", "resources/é.txt")
            (repo / ".flatpak").mkdir()
            (repo / ".flatpak" / "manifest.yml").write_text("test")
            output = subprocess.run(
                [sys.executable, str(SCRIPT), str(repo)], text=True,
                capture_output=True, check=True,
            ).stdout
            self.assertIn("release_relevant_dirty: yes\n", output)


if __name__ == "__main__":
    unittest.main()
