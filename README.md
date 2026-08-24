# Distributed Cloud Storage

This project is the Phase 1 foundation for a distributed personal cloud storage system built in modern C++.

## Overview

This repository establishes the initial project structure, CMake configuration, and minimal executable entry points for:

- `cloud-server`
- `cloud-client`

The implementation remains intentionally minimal. Networking, persistence, authentication, transfer logic, and business features are intentionally not included in this phase.

## Build

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

## Run

```bash
./cloud-server
./cloud-client
```
