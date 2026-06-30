# SysMonCLI Architecture

## Overview
SysMonCLI is a multithreaded command-line utility for monitoring Linux system resources. It is built using modern C++17 paradigms and demonstrates safe multithreading, modular design, and efficient parsing of the `/proc` virtual filesystem.

## Components

### 1. ProcReader (Data Collection)
Responsible for parsing the `/proc` filesystem. It reads overall CPU statistics from `/proc/stat`, system memory usage from `/proc/meminfo`, and iterates through numeric directories in `/proc` to parse individual process details from `/proc/[pid]/status`, `/proc/[pid]/cmdline`, and `/proc/[pid]/stat`.

### 2. Monitor (Concurrency & Aggregation)
The background engine of the application. It creates an isolated worker thread (`std::thread`) that continuously polls `ProcReader` at a specified interval. It handles data synchronization and concurrency control by locking the shared system state with `std::mutex` so that the main thread can safely read snapshots of the metrics.

### 3. CLI (User Interaction & Control)
The controller layer that runs on the main thread. It continuously polls `std::cin` for user commands (non-blocking simulation via `poll()`). It accesses the thread-safe snapshots from the `Monitor`, applies any user-defined filters or sort constraints, and pushes the data to the `Reporter`.

### 4. Reporter (Presentation)
Handles all terminal I/O for displaying data. It formats byte values, clears the screen via ANSI escape codes, and produces tabular visual output for processes and system-level stats.

### 5. Process (Data Structure)
An object-oriented data structure representing an active task.

## Threading Model
- **Worker Thread**: Iterates reading `/proc`, sleeps for `interval`, updates shared variables.
- **Main Thread**: Handles user input and UI refresh. Blocks for max 1 second waiting for input. If timeout occurs, it fetches the newest state and refreshes the console.
- **Synchronization**: `Monitor` exposes getter methods that use `std::lock_guard<std::mutex>` to return copies of the data to the main thread securely.
