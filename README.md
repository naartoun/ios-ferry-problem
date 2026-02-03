# System Synchronization Solver (River Crossing Problem)

A robust concurrency solution implemented in **C** intended to solve a modified version of the "River Crossing" synchronization problem. The program manages concurrent processes representing vehicles and a ferry, coordinating their access to shared resources without deadlocks or race conditions.

## 🧠 Core Concepts
This project demonstrates advanced **System Programming** concepts within a Linux/POSIX environment:

* **Inter-Process Communication (IPC):** Uses **Shared Memory** (`mmap`) to share state between independent processes.
* **Synchronization Primitives:** Implements complex logic using **POSIX Semaphores** to manage queues and critical sections.
* **Process Management:** Orchestrates life-cycle of child processes generated via `fork()`.
* **Deadlock Prevention:** Ensures smooth operation of the ferry cycle even under high load or edge-case constraints.

## 🔧 Technical Implementation
The solution simulates a ferry system transferring cars and trucks across a river based on specific constraints:

* **Trucks:** Require larger capacity (weight: 3) and specific handling logic.
* **Cars:** Standard capacity unit (weight: 1).
* **Ferry:** Operates as a master process controlling the flow between two harbors (`PR0`, `PR1`).

## ⚠️ Academic Integrity Disclaimer
This repository contains the source code for a university project. It is published for **educational and portfolio purposes only**.
Current students of FIT VUT are strongly advised **not to copy** any part of this code for their own assignments, as it may violate academic integrity policies and result in disciplinary action.
