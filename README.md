# Mini Container Engine

A lightweight containerization engine developed in **C** to demonstrate fundamental **Operating System** concepts such as process management, CPU scheduling, synchronization, inter-process communication (IPC), memory management, deadlock handling, and container isolation.

## Features

* Process creation using `fork()` and `execvp()`
* FCFS, Priority, and Serial Round Robin scheduling
* FIFO page replacement simulation
* Deadlock prevention using resource safety checks
* Inter-process communication using Pipes
* File synchronization using `flock()`
* Isolated workspace for each container
* Execution logging with waiting time, turnaround time, and Gantt chart

## Project Structure

```text
mini-container-engine/

├── src/
│   ├── enginemain.c
│   ├── bankingapp.c
│   └── transaction_logic.c
│
├── screenshots/
├── sample_output/
│   └── execution_log.txt
│
├── README.md
└── LICENSE
```

## Operating System Concepts

| Concept            | Implementation                                       |
| ------------------ | ---------------------------------------------------- |
| Process Management | `fork()`, `execvp()`, `wait()`                       |
| CPU Scheduling     | FCFS, Priority Scheduling, Serial Round Robin        |
| Synchronization    | File locking using `flock()`                         |
| IPC                | Pipes                                                |
| Deadlock Handling  | Resource safety check inspired by Banker's Algorithm |
| Memory Management  | FIFO Page Replacement                                |
| Isolation          | Separate workspace for each container                |

## How It Works

```text
Mini Container Engine
        │
        ▼
Creates Container Process
        │
        ▼
Creates Isolated Workspace
        │
        ▼
Performs Resource Safety Check
        │
        ▼
Executes Container
        │
        ▼
Banking Application
        │
        ▼
Transaction Logic
        │
        ▼
Pipe Communication + File Synchronization
```

## Technologies Used

* C
* Linux
* GCC
* POSIX System Calls
* File I/O

## Build

```bash
gcc src/enginemain.c -o enginemain
gcc src/bankingapp.c -o bankingapp
gcc src/transaction_logic.c -o transaction_logic
```

## Run

```bash
./enginemain
```

## License

This project is licensed under the MIT License.