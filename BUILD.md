# MyGit — C++17

University data structures project: an interactive, local version-control CLI. The base commands and bonus items 4 (prefix search), 9 (file manager), and 10 (branch tree display) are implemented. Keep the original course README and assignment PDF unchanged.

## Build and run

Install a C++17 compiler and CMake. On Windows, install the **Desktop development with C++** workload in Visual Studio, open the folder containing `CMakeLists.txt` using **File > Open > Folder**, then configure and build `mygit.exe`.

For a build that uses Windows BCrypt, no additional crypto package is needed on Windows. If your checkout's `CMakeLists.txt` uses OpenSSL on Windows, install OpenSSL (for example, `vcpkg install openssl:x64-windows`) and configure CMake with its toolchain or `OPENSSL_ROOT_DIR`. Linux builds use OpenSSL development libraries.

```sh
cmake -S . -B build
cmake --build build --config Debug
```

Pass a separate empty working directory as the program argument; do not run the demonstration inside the source repository. The executable is usually `build/mygit` (single-config Linux) or `build/Debug/mygit.exe` (multi-config Windows). In Visual Studio, set the working-directory argument in Debug and Launch Settings, choose `mygit.exe`, and run using Ctrl+F5.

## Demonstration (inside MyGit)

```text
help
git init
git register "Test User" test@example.com
mkdir docs
cd docs
write notes.txt "first line\nsecond line"
write -a notes.txt "\nthird line"
cat notes.txt
git add .
git commit -m "Fix file notes"
git branch feature
git search --prefix "fi"
git branch
cd /
tree
exit
```

The prompt displays the current directory. The file manager accepts `touch`, `write [-a]`, `cat`, `mkdir`, `cd`, `ls`, `rm [-r]`, and `tree`. Local working-file paths are relative to the prompt and cannot escape the working area. `.mygit` and `.git` are excluded. Local remote/clone paths retain support for separate external repositories. Prefix search matches commit-message word beginnings and branch names, case-insensitively for ASCII, and prints unique commits newest-first. The original `git search "keyword"` still performs its original substring search.

## Tests

If the CMake configuration includes test targets, run:

```sh
ctest --test-dir build -C Debug --output-on-failure
```

Alternatively, on Linux:

```sh
c++ -std=c++17 tests/test_structures.cpp -o structures_test
./structures_test
python tests/test_cli.py build/mygit
```

All 9 custom data structures and 20 CLI integration scenarios (15 base, 5 bonus) passed on GCC 14.2/Linux with OpenSSL 3.5.7. The bonus version has not yet been run under native Windows/MSVC. Python is only a test driver, not a runtime dependency. Tests use temporary repositories.

## Scope

Single-user, local filesystem remote, ordinary text files and valid metadata. Base merges remain single-parent and file-level. No other bonus items are claimed. The prefix index is rebuilt on startup, clone and pull; new commits and branches are indexed during the session. ASCII case folding is used; Unicode case folding and all platform-specific aliases, hard links, concurrent external filesystem changes and crash recovery are not exhaustively tested.

The updated Persian report is `docs/MyGit-Report.pdf`.
