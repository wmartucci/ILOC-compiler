# ILOC Compiler

A compiler implementation for the ILOC (Intermediate Language for Optimizing Compilers) instruction set, written in C. This project provides tools for parsing, analyzing, optimizing, and scheduling ILOC code.

## Overview

ILOC is an intermediate representation commonly used in compiler construction for teaching and research. This compiler implements a complete toolchain for processing ILOC programs, including parsing, register renaming, dependency analysis, and instruction scheduling.

## Features

- **ILOC Parser**: Complete parser for ILOC assembly language
- **Register Renaming**: Implements register renaming to eliminate false dependencies
- **Dependency Graph Construction**: Builds dependency graphs for instruction scheduling
- **Instruction Scheduler**: Schedules instructions to optimize execution

## Project Structure

```
src/
├── main.c          # Entry point and command-line interface
├── parser.c/h      # ILOC parser implementation
├── renamer.c/h     # Register renaming pass
├── scheduler.c/h   # Instruction scheduling implementation
├── graph.c/h       # Dependency graph data structures
├── block.c/h       # Basic block management
├── sets.c/h        # Set operations for dataflow analysis
├── operation.h     # ILOC operation definitions
├── memwrap.c/h     # Memory management utilities
├── Makefile        # Build configuration
└── README          # Additional documentation
```

## Building

The project uses a Makefile for building. To compile the compiler:

```bash
cd src
make
```

This will generate the executable for the ILOC compiler.

## Usage

```bash
./schedule <input-file>
```

The compiler reads ILOC assembly code from the input file and performs the requested transformations or analyses.

## Author

[@wmartucci](https://github.com/wmartucci)
