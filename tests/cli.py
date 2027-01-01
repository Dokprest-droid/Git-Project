"""Black-box checks. Each run starts a new process to verify persistence."""
import hashlib
import pathlib
import subprocess
import sys
import tempfile
import unittest

exe = pathlib.Path(sys.argv.pop(1)).resolve()


class MyGit(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = pathlib.Path(tmp.name)
        self.root = self.base / 'workspace'
        self.root.mkdir()
        self.meta = self.root / '.mygit'
        self.file = self.root / 'notes.txt'
        self.run_cli('git init', 'git register "Ali Zandian" ali@example.com')

    def run_cli(self, *commands, root=None, error=False):
        result = subprocess.run([exe, root or self.root], input='\n'.join((*commands, 'exit', '')),
                                text=True, capture_output=True, timeout=15)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual('Error:' in result.stdout, error, (commands, result.stdout))
        return result.stdout

    def reject(self, cmd, root=None):
        return self.run_cli(cmd, root=root, error=True)

    def commit(self, msg='add notes'):
        self.run_cli('git add .', 'git commit -m "' + msg + '"')
        return self.tip()

    def tip(self, name='main'):
        return (self.meta / 'refs/heads' / name).read_text().splitlines()[0]

    def first(self):
        self.file.write_text('first line')
        return self.commit()

    def conflict(self):
        self.first()
        self.run_cli('git branch feature', 'git checkout feature')
        self.file.write_text('changed in feature')
        self.commit('edit notes in feature')
        self.run_cli('git checkout main')
        self.file.write_text('changed in main')
        self.commit('edit notes in main')
        self.assertIn('CONFLICT: notes.txt', self.run_cli('git merge feature'))

    def test_initial(self):
        self.assertIn('No commits yet', self.run_cli('git log'))
        for cmd in ['git init', 'git checkout main', 'git branch x', 'git commit -m "bad"',
                    'git register A bad', 'git add ../x', 'git add /tmp', 'git add .mygit/HEAD',
                    'git add .git', 'git rm unknown', 'git add "missing', 'git bogus', 'status']:
            self.reject(cmd)
        self.assertIn('git conflict', self.run_cli('help'))
        self.reject('git status', self.base)
        self.reject('git commit -m bad', self.base)
        self.run_cli('git init', root=self.base)
        (self.base / 'file').write_text('v1')
        self.run_cli('git add file', root=self.base)
        self.reject('git commit -m bad', self.base)

    def test_snapshot(self):
        folder = self.root / 'some dir'
        folder.mkdir()
        f = folder / 'a b.txt'
        f.write_bytes(b'hello\n')
        self.run_cli('git add "some dir"')
        f.write_text('second')
        out = self.run_cli('git status')
        self.assertIn('Modified:', out)
        self.assertIn('Staged:', out)
        self.run_cli('git commit -m initial')
        one = self.tip()
        obj = self.meta / 'commits' / one
        self.assertIn(hashlib.sha1(b'blob 6\0hello\n').hexdigest(), (obj / 'meta').read_text())
        self.run_cli('git restore "some dir/a b.txt"')
        self.assertEqual(f.read_bytes(), b'hello\n')
        self.file.write_text('b')
        self.commit()
        self.file.unlink()
        self.assertIn('Deleted:', self.run_cli('git status'))
        last = self.commit('delete notes')
        saved = self.meta / 'commits' / last
        self.assertIn(one, (saved / 'meta').read_text())
        self.assertFalse(any((saved / 'files').iterdir()))
        self.assertIn('D notes.txt', self.run_cli('git show ' + last))
        self.assertNotIn('notes.txt', self.run_cli('git ls-files'))
        self.run_cli('git checkout ' + one, 'git checkout main')
        self.assertEqual(f.read_bytes(), b'hello\n')

    def test_restore_and_rm(self):
        self.first()
        self.file.write_text('changed')
        self.run_cli('git add .', 'git restore --staged notes.txt')
        self.assertEqual(self.file.read_text(), 'changed')
        self.run_cli('git restore notes.txt')
        self.assertEqual(self.file.read_text(), 'first line')
        self.run_cli('git rm notes.txt')
        self.assertFalse(self.file.exists())
        self.assertNotIn('notes.txt', self.run_cli('git ls-files'))
        self.run_cli('git restore --staged notes.txt', 'git restore notes.txt')
        extra = self.root / 'extra'
        extra.write_text('temp')
        self.run_cli('git add extra', 'git rm extra')
        self.assertFalse(extra.exists())
        self.assertIn('clean', self.run_cli('git status'))
        self.file.write_text('new')
        self.run_cli('git add .')
        self.file.write_text('first line')
        self.assertIn('clean', self.run_cli('git add .', 'git status'))

    def test_pdf_session(self):
        self.conflict()
        self.assertIn('<<<<<<< ours\nchanged in main\n=======\nchanged in feature\n>>>>>>> theirs',
                      self.file.read_text())
        for cmd in ['git merge feature', 'git checkout main', 'git commit -m bad',
                    'git push main', 'git conflict resolve notes.txt --use manual']:
            self.reject(cmd)
        old = self.tip()
        self.run_cli('git conflict resolve notes.txt --use theirs')
        self.assertFalse((self.meta / 'MERGE_STATE').exists())
        self.assertEqual(self.file.read_text(), 'changed in feature')
        log = self.run_cli('git log')
        self.assertNotIn('edit notes in feature', log)
        self.assertIn("Merge branch 'feature' into 'main'", log)
        obj = self.meta / 'commits' / self.tip()
        self.assertEqual((obj / 'meta').read_text().splitlines()[0], old)
        self.assertTrue((obj / 'files/notes.txt').exists())

    def test_abort_manual_and_ours(self):
        self.conflict()
        self.run_cli('git merge --abort')
        self.assertEqual(self.file.read_text(), 'changed in main')
        self.run_cli('git merge feature')
        self.file.write_text('my choice')
        self.run_cli('git conflict resolve notes.txt --use manual')
        self.assertEqual(self.file.read_text(), 'my choice')
        self.run_cli('git merge feature', 'git conflict resolve notes.txt --use ours')
        self.assertEqual(self.file.read_text(), 'my choice')

    def test_multiple_conflicts(self):
        self.first()
        other = self.root / 'other'
        other.write_text('base')
        self.commit()
        self.run_cli('git branch b', 'git checkout b')
        other.write_text('new')
        self.file.unlink()
        (self.root / 'added').write_text('only on b')
        self.commit()
        self.run_cli('git checkout main')
        other.unlink()
        self.file.write_text('main')
        self.commit()
        self.run_cli('git merge b')
        self.assertIn('new: added', self.run_cli('git status'))
        self.run_cli('git conflict resolve notes.txt --use theirs')
        self.assertFalse(self.file.exists())
        self.run_cli('git conflict resolve other --use theirs')
        self.assertEqual(other.read_text(), 'new')
        self.assertIn('clean', self.run_cli('git status'))

    def test_branch_search(self):
        one = self.first()
        self.reject('git branch bad.name')
        self.run_cli('git branch A', 'git checkout A', 'git branch B', 'git checkout B')
        self.file.write_text('B')
        self.commit('notes notes')
        self.run_cli('git checkout main')
        self.file.write_text('main')
        self.commit('latest notes')
        self.run_cli('git checkout B')
        log = self.run_cli('git log')
        self.assertNotIn('latest', log)
        self.assertEqual(log.count(one), 1)
        out = self.run_cli('git search notes')
        self.assertLess(out.index('notes notes'), out.index('latest notes'))
        self.assertLess(out.index('latest notes'), out.index('add notes'))
        self.run_cli('git checkout ' + one)
        self.assertIn('Detached', self.run_cli('git status'))
        self.reject('git branch X')
        self.reject('git commit -m x')
        self.assertEqual(self.run_cli('git log').count('commit '), 1)
        self.run_cli('git checkout main')
        (self.root / 'tmp').touch()
        self.reject('git checkout B')

    def test_revert_and_squash(self):
        one = self.first()
        self.run_cli('git branch x', 'git checkout x')
        self.file.write_text('v2')
        self.commit()
        self.run_cli('git checkout main', 'git merge x')
        self.assertEqual(self.file.read_text(), 'v2')
        self.reject('git revert ' + one)
        self.run_cli('git revert ' + self.tip())
        self.assertEqual(self.file.read_text(), 'first line')
        self.reject('git revert ' + one)
        self.assertTrue(self.file.exists())

    def test_remote(self):
        self.first()
        self.run_cli('git remote ../server', 'git push main', 'git branch dev', 'git checkout dev')
        self.file.write_text('dev')
        self.commit()
        self.run_cli('git push dev', 'git pull-request dev main -m "add dev"')
        self.reject('git pull-request dev main -m duplicate')
        self.run_cli('git pull-request --reject 1', 'git pull-request dev main -m again',
                     'git pull-request --accept 2')
        self.assertIn('MERGED', self.run_cli('git pull-request --list'))
        self.run_cli('git checkout main')
        self.reject('git push main')
        self.run_cli('git pull main')
        self.assertEqual(self.file.read_text(), 'dev')
        self.assertEqual(self.tip(), self.tip('dev'))
        self.run_cli('git clone server copy', 'git status', root=self.base)
        copy = self.base / 'copy'
        self.assertEqual((copy / 'notes.txt').read_text(), 'dev')
        self.reject('git clone server copy', self.base)
        self.run_cli('git register Bob b@x', root=copy)
        self.file.write_text('upstream')
        self.commit()
        self.run_cli('git push main')
        self.run_cli('git pull main', root=copy)
        self.assertEqual((copy / 'notes.txt').read_text(), 'upstream')
        (copy / 'notes.txt').write_text('dirty')
        self.reject('git pull main', copy)
        self.run_cli('git add .', 'git commit -m local', root=copy)
        self.reject('git pull main', copy)

    def test_noop_merge_and_detached(self):
        one = self.first()
        self.run_cli('git branch old')
        self.assertIn('Already up to date', self.run_cli('git merge old'))
        self.run_cli('git checkout ' + one)
        for cmd in ['git rm notes.txt', 'git register X x@y', 'git revert ' + one,
                    'git merge old', 'git push main', 'git add .']:
            self.reject(cmd)
        self.run_cli('git checkout main')
        self.assertEqual(self.tip(), one)

    def test_branch_from_remote(self):
        self.first()
        self.run_cli('git remote ../server', 'git push main')
        self.run_cli('git clone server second', root=self.base)
        self.run_cli('git branch dev', 'git checkout dev')
        self.file.write_text('from dev')
        self.commit('feature')
        self.run_cli('git push dev')
        other = self.base / 'second'
        self.run_cli('git pull dev', root=other)
        self.assertEqual((other / 'notes.txt').read_text(), 'first line')
        self.run_cli('git checkout dev', root=other)
        self.assertEqual((other / 'notes.txt').read_text(), 'from dev')
        self.assertIn('add notes', self.run_cli('git log', root=other))

    def test_protected_paths(self):
        real = self.root / '.git'
        real.mkdir()
        (real / 'config').write_text('private')
        self.first()
        self.assertNotIn('.git', self.run_cli('git ls-files'))
        self.reject('git rm .git/config')
        self.assertEqual((real / 'config').read_text(), 'private')
        unrelated = self.base / 'outside'
        unrelated.write_text('unchanged')
        try:
            (self.root / 'link').symlink_to(unrelated)
        except OSError:
            return
        self.reject('git add link')
        self.assertEqual(unrelated.read_text(), 'unchanged')

    def test_push_child_before_main(self):
        first = self.first()
        self.run_cli('git branch child', 'git checkout child')
        self.file.write_text('child')
        self.commit('child')
        self.run_cli('git remote ../server', 'git push child')
        self.run_cli('git clone server copied', root=self.base)
        copied = self.base / 'copied'
        self.run_cli('git checkout child', root=copied)
        self.assertEqual((copied / 'notes.txt').read_text(), 'child')
        self.assertIn(first, self.run_cli('git log', root=copied))
        self.run_cli('git checkout main', root=copied)
        self.assertFalse((copied / 'notes.txt').exists())

    def test_revert_rejects_intermediate_change(self):
        first = self.first()
        self.file.write_text('second')
        self.commit('second')
        self.file.write_text('first line')
        self.commit('same content again')
        self.reject('git revert ' + first)
        self.assertEqual(self.file.read_text(), 'first line')

    def test_pr_recheck(self):
        self.first()
        self.run_cli('git remote ../server', 'git push main', 'git branch b', 'git push b',
                     'git pull-request b main -m request')
        self.file.write_text('target moved')
        self.commit()
        self.run_cli('git push main')
        self.reject('git pull-request --accept 1')
        self.assertIn('OPEN', self.run_cli('git pull-request --list'))


if __name__ == '__main__':
    unittest.main()
