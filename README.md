# Parallel Processing with Signals and Pipes

A C program that distributes bitwise operations across 3 child processes using pipes for communication and signals for completion notification.

## What It Does

The program creates 3 worker processes (cores) that run in parallel. Each core:

1. Receives tasks from the main process
2. Performs a bitwise AND operation: `task_id & ((1 << n) - 1)`
3. Returns the result and signals completion

The main process dynamically assigns tasks to whichever core becomes available first, maximizing throughput.

## Compilation

```bash
gcc -o scheduler scheduler.c
```

## Usage

```bash
./scheduler <numTasks> <numBits>
```

**Parameters:**

- `numTasks`: Number of tasks to process (distributed across 3 cores)
- `numBits`: Maximum bit width for operations (generates random n in range [1, numBits])

**Examples:**

```bash
# Process 15 tasks with 8-bit operations
./parallelprocessing 15 8

# Process 100 tasks with 16-bit operations
./parallelprocessing 100 16
```

## Output

The program prints:

- Real-time task assignments and completions
- Final results grouped by which core processed them

Example:

```
Number of Tasks: 10
Number of Bits: 8
Main: Assigning task 0_5 to Core 1
Core 1: Received task: 0_5
Core 1: Result=0
...
Core 1: 0, 6, 7, 12,
Core 2: 1, 5, 8,
Core 3: 2, 3, 9,
Main: Program complete
```

## How It Works

- **Pipes**: 6 pipes enable bidirectional communication (2 per core)
- **Signals**: Each core sends `SIGRTMIN+X` when done, avoiding busy-waiting
- **Load Balancing**: Tasks assigned to first available core
- **Operation**: Extracts the lowest `n` bits from each task_id

## Key Features

✓ Non-blocking task distribution  
✓ Automatic load balancing  
✓ Signal-driven synchronization  
✓ Demonstrates IPC and multi-process coordination
