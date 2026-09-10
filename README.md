# Distributed Cloud Storage

This project serves as the Phase 1 architectural foundation for a distributed personal cloud storage system built in modern C++.

## Overview

This repository establishes the initial project directories, CMake configuration, and minimal executable entry points for the storage components. 

The implementation remains intentionally minimal during this phase. Networking, persistence, authentication, transfer logic, and business features are deferred to subsequent development phases.

---

## Project Flow & Architecture

GitHub automatically processes the diagram blocks below into visual charts.

### 1. Build & Component Structure
This structural diagram outlines how the CMake build system splits your source files into two distinct binaries.

```mermaid
graph TD
    subgraph Client Application
        A[cloud-client Executable] --> B[Client Entry Point /src]
    end

    subgraph Build System
        C[CMakeLists.txt Configuration] -->|Generates| A
        C -->|Generates| D[cloud-server Executable]
    end

    subgraph Server Application
        D --> E[Server Entry Point /src]
    end

    B -.->|Phase 2 Network Layer| E
```

### 2. Conceptual Data Flow (Target Sequence)
sequenceDiagram
    autonumber
    actor User as "Client User"
    participant Client as "cloud-client"
    participant Server as "cloud-server"
    database Storage as "Disk Storage"

    User->>Client: Request file upload (e.g., photo.jpg)
    Client->>Server: Initialize connection & send metadata (File Name, Size)
    Server->>Client: Acknowledge transfer request (Ready)
    
    loop Stream Data
        Client->>Server: Send binary file chunks
    end
    
    Server->>Storage: Commit chunks to physical disk
    Storage-->>Server: File write success
    Server-->>Client: Transfer complete confirmation
    Client-->>User: Display success message


### Directory Layout
*   `docs/`: Design documents and project references.
*   `include/`: Shared header files and interface declarations.
*   `src/`: Main entry points and implementations for both binaries.
*   `tests/`: Unit tests and system validation suites.

---

## Getting Started

### Build Instructions

Compile the binaries locally using standard CMake routines:

```bash
mkdir -p build
cd build
cmake ..
cmake --build .
```

### Running the Executables

Once built, you can execute the target binaries independently from the build path:

```bash
# Start the cloud server instance
./cloud-server

# Run the cloud client program
./cloud-client
```
