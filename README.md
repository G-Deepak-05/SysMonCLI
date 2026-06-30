# SysMonCLI

SysMonCLI is a lightweight, multithreaded command-line Linux system monitor written in C++17. It continuously monitors CPU usage, memory statistics, and lists active processes directly by parsing the `/proc` virtual filesystem.

## Features
- **Live System Information:** Reads directly from `/proc`
- **Background Threading:** Producer-consumer thread model using `std::thread`, `std::mutex`, and `std::atomic`
- **Process Information:** Detailed display of PID, Name, CPU usage, and Memory per process.
- **Sorting & Filtering:** Interactive commands to sort (CPU, MEM, PID, NAME) or filter by name.

## Build Requirements
- Linux OS (Ubuntu, Debian, Fedora, etc.)
- C++17 Compatible Compiler (GCC 11+)
- CMake (3.10+)

## Building the Project

### On Linux Natively
```bash
mkdir build
cd build
cmake ..
make
```

### On macOS / Windows (Using Docker)
Since this tool relies on the Linux `/proc` filesystem, it cannot run natively on macOS or Windows. A `Dockerfile` is provided so you can build and run it within a Linux container.
```bash
# Build the Docker image
docker build -t sysmoncli .

# Run the container interactively
docker run -it --rm sysmoncli
```

## Running

Run with default 1-second refresh interval:
```bash
./SysMonCLI
```

Run with custom refresh interval (e.g., 2 seconds):
```bash
./SysMonCLI --interval 2
```

## Interactive Commands
While the application is running, type commands and press Enter:
- `sort cpu`   - Sort by CPU usage
- `sort mem`   - Sort by Memory usage
- `sort pid`   - Sort by Process ID
- `sort name`  - Sort alphabetically by Process Name
- `filter <name>` - Filter processes containing the text (e.g., `filter chrome`)
- `clear`      - Clear the active filter
- `refresh`    - Force UI refresh
- `quit` (or `q`) - Exit the application

## Documentation
See [Architecture](docs/architecture.md) for internal design details.
