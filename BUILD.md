# Build and run MyGit

This project is a C++17 implementation of the base commands in the course PDF. Optional features are not included.

## Windows (Visual Studio)

Open the existing repository folder with **File > Open > Folder**. Install the Desktop development with C++ workload and CMake tools if needed. Use the x64 Debug or Release configuration and the **mygit.exe** startup target.

SHA-1 uses Windows BCrypt. An external OpenSSL installation is unnecessary on Windows.

To use the terminal in Visual Studio, run these commands from the repository folder:

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
New-Item -ItemType Directory -Force "$HOME\MyGitTest"
.\build\Debug\mygit.exe "$HOME\MyGitTest"
```

The executable path may differ if you use the IDE's own CMake output folder or a single-configuration generator. Set the working directory argument to a separate test folder when launching through the IDE. Use a new empty folder for your first test.

## Linux

Install CMake, a C++17 compiler and the OpenSSL development package. SHA-1 uses OpenSSL only in Hasher.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/mygit ../mygit-demo
```

## Try the program

Inside MyGit, enter:

```text
git init
git register "Test User" test@example.com
```

Create a text file named notes.txt in the test folder using your editor. Then enter:

```text
git add .
git status
git commit -m "First commit"
git log
git branch feature
git checkout feature
exit
```

The program stores data in .mygit. The commands in this interactive program operate on its own repository. Use the real Git command line or Visual Studio Git Changes to manage the source project's GitHub history.

Python 3.8 or later is optional and only needed for the CLI test suite. The C++ executable itself does not need Python.

## Verification and limitations

The seven custom data structures and 15 CLI integration scenarios passed with GCC 14.2 on Linux. Native Visual Studio execution has not been checked in this environment. Tests are in tests/. See docs/MyGit-Report.pdf for the required analysis. The implementation assumes ordinary text files, a single user and valid repository metadata. Abrupt power loss during multi-file writes and every platform-specific filesystem edge case have not been tested.
