"""Integration tests. Python is used only to drive the C++ executable."""
import hashlib
import time
import pathlib
import re
import subprocess
import sys
import tempfile
import unittest

EXE = pathlib.Path(sys.argv.pop(1)).resolve()

class CliTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = pathlib.Path(self.tmp.name)
        self.work = self.root / 'work'
        self.work.mkdir()

    def tearDown(self):
        self.tmp.cleanup()

    def run_cli(self, *lines, where=None):
        result = subprocess.run([str(EXE), str(where or self.work)], input='\n'.join((*lines, 'exit'))+'\n', text=True, capture_output=True, timeout=10)
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        return result.stdout

    def ok(self, *lines, where=None):
        out = self.run_cli(*lines, where=where)
        self.assertNotIn('Error:', out)
        return out

    def write(self, path, text, where=None):
        p = (where or self.work) / path
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding='utf-8')

    def init(self):
        self.ok('git init', 'git register "Test User" test@example.com')

    def commit(self, msg, where=None):
        out = self.ok('git add .', f'git commit -m "{msg}"', where=where)
        return re.search(r'\[\S+ ([0-9a-f]{40})\]', out).group(1)

    def base(self):
        self.init(); self.write('a.txt','one'); return self.commit('first')

    def conflict(self):
        first = self.base()
        self.ok('git branch feature','git checkout feature')
        self.write('a.txt','theirs'); feature = self.commit('feature change')
        self.ok('git checkout main'); self.write('a.txt','ours'); main = self.commit('main change')
        self.assertIn('CONFLICT:', self.ok('git merge feature'))
        return first, feature, main

    def test_init_and_errors(self):
        self.assertIn('Error:',self.run_cli('git status'))
        self.assertIn('No commits yet',self.ok('git init','git log'))
        self.assertIn('Error:', self.run_cli('git init'))
        self.assertIn('Error:', self.run_cli('git register X invalid'))
        self.assertIn('Error:', self.run_cli('git branch feature'))
        self.assertIn('Error:', self.run_cli('git add "broken'))
        self.assertIn('Error:', self.run_cli('git commit -m "x"'))

    def test_staging_snapshot_and_restore(self):
        self.init(); self.write('a file.txt','one'); self.ok('git add "a file.txt"')
        self.write('a file.txt','two'); out=self.ok('git status')
        self.assertIn('Staged:',out); self.assertIn('Modified:',out)
        c1=re.search(r'\[main ([0-9a-f]{40})\]',self.ok('git commit -m "first"')).group(1)
        self.ok('git restore "a file.txt"'); self.assertEqual((self.work/'a file.txt').read_text(),'one')
        self.write('b.txt','b'); c2=self.commit('second'); self.write('c.txt','c'); c3=self.commit('third')
        commits=self.work/'.mygit/commits'; manifest=(commits/c3/'manifest').read_text()
        self.assertIn(c1,manifest); self.assertFalse((commits/c3/'files/a file.txt').exists())
        expected=hashlib.sha1(b'blob 3\x00one').hexdigest(); self.assertIn(expected,manifest)
        self.assertIn(c2,self.ok('git log')); self.assertIn('new: c.txt',self.ok('git show '+c3))
        self.write('c.txt','edited'); self.ok('git add c.txt','git restore --staged c.txt'); self.assertIn('Modified:',self.ok('git status'))

    def test_rm(self):
        c=self.base(); self.write('new.txt','new'); self.ok('git add new.txt','git rm new.txt'); self.assertNotIn('new.txt',self.ok('git ls-files'))
        self.ok('git rm a.txt'); self.assertFalse((self.work/'a.txt').exists()); self.assertIn('deleted:',self.ok('git status'))
        self.assertNotIn('a.txt',self.ok('git ls-files')); self.ok('git commit -m "delete"'); self.assertNotIn('a.txt',self.ok('git ls-files'))

    def test_branch_log_detached(self):
        c1=self.base(); self.ok('git branch f','git checkout f','git branch nested','git checkout nested')
        self.write('a.txt','next'); c2=self.commit('next'); log=self.ok('git log'); self.assertLess(log.index(c2),log.index(c1)); self.assertEqual(log.count(c1),1)
        self.ok('git checkout '+c1); self.assertIn('Detached HEAD',self.ok('git status')); self.assertIn('Error:',self.run_cli('git branch invalid')); self.assertIn('Error:',self.run_cli('git add .')); self.ok('git checkout main')
        self.assertEqual((self.work/'a.txt').read_text(),'one')

    def test_conflict_restart(self):
        first, feature, main=self.conflict(); self.assertIn('<<<<<<< ours',(self.work/'a.txt').read_text()); self.assertIn('Error:',self.run_cli('git conflict resolve a.txt --use manual'))
        self.ok('git conflict resolve a.txt --use theirs'); self.assertEqual((self.work/'a.txt').read_text(),'theirs'); self.assertFalse((self.work/'.mygit/MERGE_STATE').exists())
        log=self.ok('git log'); self.assertIn(main,log); self.assertIn(first,log); self.assertNotIn(feature,log); self.assertIn('Merge branch',log)

    def test_merge_abort(self):
        self.conflict(); self.ok('git merge --abort'); self.assertEqual((self.work/'a.txt').read_text(),'ours'); self.assertIn('Working area clean',self.ok('git status'))

    def test_clean_merge_and_revert(self):
        self.base(); self.ok('git branch f','git checkout f'); self.write('b.txt','feature'); self.commit('feature'); self.ok('git checkout main'); self.write('c.txt','main'); self.commit('main')
        merge=re.search(r'\[main ([0-9a-f]{40})\]',self.ok('git merge f')).group(1); self.assertEqual((self.work/'b.txt').read_text(),'feature'); self.assertTrue((self.work/'.mygit/commits'/merge/'files/b.txt').exists())
        self.ok('git revert '+merge); self.assertFalse((self.work/'b.txt').exists()); self.assertTrue((self.work/'c.txt').exists())

    def test_revert_rejected(self):
        first=self.base(); self.write('a.txt','changed'); self.commit('later'); self.assertIn('Error:',self.run_cli('git revert '+first)); self.assertEqual((self.work/'a.txt').read_text(),'changed')

    def test_search(self):
        self.base(); self.write('b.txt','b'); c2=self.commit('fix fix'); self.write('c.txt','c'); c3=self.commit('fix'); out=self.ok('git search fix'); self.assertLess(out.index(c2),out.index(c3)); self.assertIn('Score: 2',out)

    def test_remote_pr_and_pull(self):
        self.base(); remote=self.root/'remote'; clone=self.root/'clone'; self.ok(f'git remote "{remote}"','git push main'); self.ok(f'git clone "{remote}" "{clone}"',where=self.root)
        self.assertEqual((clone/'a.txt').read_text(),'one'); self.ok('git branch feature','git checkout feature'); self.write('b.txt','feature'); c=self.commit('feature'); self.ok('git push feature','git pull-request feature main -m "feature PR"'); self.assertIn('OPEN',self.ok('git pull-request --list')); self.ok('git pull-request --accept 1'); self.assertIn('MERGED',self.ok('git pull-request --list')); self.ok('git pull main',where=clone); self.assertEqual((clone/'b.txt').read_text(),'feature'); self.assertIn(c,self.ok('git log',where=clone))

    def test_nested_files_and_deleted_add(self):
        self.init(); self.write('folder/sub/a.txt','a'); self.commit('nested')
        self.assertIn('folder/sub/a.txt',self.ok('git ls-files'))
        (self.work/'folder/sub/a.txt').unlink(); self.ok('git add folder')
        self.assertIn('deleted:',self.ok('git status')); self.ok('git restore folder/sub/a.txt')
        self.assertFalse((self.work/'folder/sub/a.txt').exists())
        self.ok('git restore --staged folder/sub/a.txt','git restore folder/sub/a.txt')
        self.assertEqual((self.work/'folder/sub/a.txt').read_text(),'a')

    def test_manual_resolution(self):
        self.conflict(); self.write('a.txt','both'); self.ok('git conflict resolve a.txt --use manual')
        self.assertEqual((self.work/'a.txt').read_text(),'both'); self.assertIn('Working area clean',self.ok('git status'))

    def test_remote_divergence(self):
        self.base(); remote=self.root/'remote'; clone=self.root/'clone'; self.ok(f'git remote "{remote}"','git push main'); self.ok(f'git clone "{remote}" "{clone}"',where=self.root)
        self.ok('git register Test test@example.com',where=clone); self.write('b.txt','remote update'); self.commit('remote update'); self.ok('git push main')
        self.write('c.txt','local update',where=clone); self.commit('local update',where=clone)
        self.assertIn('Error:',self.run_cli('git push main',where=clone)); self.assertIn('Error:',self.run_cli('git pull main',where=clone))

    def test_push_child_only(self):
        first=self.base(); self.ok('git branch child','git checkout child'); self.write('b.txt','child'); tip=self.commit('child')
        remote=self.root/'remote'; clone=self.root/'clone'; self.ok(f'git remote "{remote}"','git push child'); self.ok(f'git clone "{remote}" "{clone}"',where=self.root)
        self.ok('git checkout child',where=clone); log=self.ok('git log',where=clone); self.assertIn(first,log); self.assertIn(tip,log)
        self.assertEqual((clone/'b.txt').read_text(),'child')

    def test_protected_paths(self):
        self.base(); self.write('.git/config','keep'); self.assertIn('Error:',self.run_cli('git add .mygit')); self.assertIn('Error:',self.run_cli('git add ../outside')); self.assertNotIn('.git/config',self.ok('git status')); self.assertEqual((self.work/'.git/config').read_text(),'keep')

    def test_bonus_prefix_incremental_and_restart(self):
        self.init()
        out=self.ok('write a.txt "one"','git add .','git commit -m "Fix file fix"', 'git branch FixUI', 'git search --prefix "FI"')
        c1=re.search(r'\[main ([0-9a-f]{40})\]',out).group(1)
        self.assertIn('FixUI',out.split('Branches:')[1]);self.assertEqual(out.split('Commits:')[1].count(c1),1)
        time.sleep(0.005)
        out=self.ok('write a.txt "two"','git add .','git commit -m "find feature"','git search --prefix fi')
        c2=re.search(r'\[main ([0-9a-f]{40})\]',out).group(1)
        results=out.split('Commits:')[1];self.assertLess(results.index(c2),results.index(c1))
        out=self.ok('git search --prefix "fI"');self.assertEqual(out.count(c1),1);self.assertIn(c2,out)
        self.assertIn('No matches',self.ok('git search --prefix zzzz'));self.assertIn('Error:',self.run_cli('git search --prefix ""'))
        self.assertIn('Score: 1',self.ok('git search fix'))

    def test_bonus_tree_branches(self):
        c1=self.base();out=self.ok('git branch feature','git checkout feature','git branch nested','git checkout nested','git branch leaf','git branch')
        self.assertIn('main',out);self.assertIn('feature [fork: '+c1+']',out);self.assertIn('* nested [fork: '+c1+']',out);self.assertIn('leaf [fork: '+c1+']',out)
        self.assertIn('    `--',out);self.ok('git checkout '+c1);self.assertNotIn('* ',self.ok('git branch'))

    def test_bonus_files_and_relative_git(self):
        self.init();out=self.ok('mkdir "sub dir/empty"','cd "sub dir"','touch a.txt','write a.txt "first\\nsecond"','write -a a.txt "\\nthird"','cat a.txt','ls','tree','git add .','git commit -m "nested"','git ls-files')
        self.assertIn('/sub dir>',out);self.assertIn('first\nsecond\nthird',out);self.assertIn('empty/',out);self.assertIn('sub dir/a.txt',out)
        self.assertEqual((self.work/'sub dir/a.txt').read_text(),'first\nsecond\nthird')
        self.ok('cd "sub dir"','rm a.txt','git add .','git restore --staged a.txt','git restore a.txt','cd ..','rm -r "sub dir/empty"','cd /')
        self.assertTrue((self.work/'sub dir/a.txt').exists());self.assertFalse((self.work/'sub dir/empty').exists())
        self.assertNotIn('.mygit',self.ok('tree'));self.assertNotIn('.mygit',self.ok('ls'))

    def test_bonus_file_protection(self):
        self.init();outside=self.root/'outside';outside.mkdir();(outside/'keep').write_text('safe')
        self.write('nested/.git/config','protected')
        for cmd in ['cd ..','write ../outside/keep "bad"','rm -r .','rm -r .mygit','cat .mygit/HEAD','rm -r nested','git add .mygit/../nested','cd /etc']:
            self.assertIn('Error:',self.run_cli(cmd),cmd)
        self.assertEqual((outside/'keep').read_text(),'safe');self.assertTrue((self.work/'nested/.git/config').exists())
        try:(self.work/'link').symlink_to(outside,target_is_directory=True)
        except (OSError,NotImplementedError):return
        self.assertIn('Error:',self.run_cli('write link/keep "bad"'));self.assertNotIn('link/',self.ok('tree'))
        self.assertEqual((outside/'keep').read_text(),'safe')

    def test_bonus_prefix_remote_and_merge(self):
        self.base();remote=self.root/'remote';clone=self.root/'clone'
        self.ok(f'git remote "{remote}"','git push main');self.ok(f'git clone "{remote}" "{clone}"',where=self.root)
        self.ok('git branch Feature','git checkout Feature','write b.txt "b"','git add .','git commit -m "PrefixTest"','git push Feature')
        out=self.ok('git pull Feature','git search --prefix pref','git search --prefix feat',where=clone)
        self.assertIn('PrefixTest',out);self.assertIn('  Feature',out)
        out=self.ok('git checkout main','git merge Feature','git search --prefix merge')
        self.assertIn('Merge branch',out.split('Commits:')[1])

if __name__ == '__main__': unittest.main(verbosity=2)
