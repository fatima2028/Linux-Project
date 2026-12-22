# Linux System Administration and Process Management Toolkit

**Student:** Fatima Kamran  
**ID:** 17477  
**Section:** L  
**Course:** Operating Systems  
**Submitted to:** Ma'am Laiba Shahi

## Project files
- `main.cpp` — menu-driven Linux administration toolkit.
- `hello_prog.cpp` — helper program executed through `exec()`.
- `Makefile` — builds both programs.
- `REPORT.pdf` — methodology, implementation and results report.

## Build and run on Ubuntu
```bash
sudo apt update
sudo apt install build-essential
make
./toolkit
```
Both executables should be in the same directory. The toolkit uses Linux/POSIX system calls and commands.

## Main modules
1. System information and monitoring
2. Process monitoring and management
3. File and directory management
4. Process creation with `fork()`
5. Program execution with `exec()`
6. Process termination and synchronization
7. File permissions with `stat()` and `chmod()`
8. Advanced features and student-file integration

## Safety
The process termination module refuses protected PIDs and asks for confirmation before sending SIGTERM. File names are restricted to the current working directory.
