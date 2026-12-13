
# Readers-Writers Synchronization Simulator is a C++20-based.

Simulates the classic Readers-Writers synchronization problem. Demonstrates multiple readers and writers accessing shared data. Implements thread synchronization using Mutexes and Semaphores. Explores Readers-Preference, Writers-Preference, and Fair FIFO scheduling. Visualizes starvation, race conditions, and synchronization correctness in real time.


## 📝 Project Description :

The **Readers-Writers Synchronization Simulator** is a C++20 multithreaded application designed to demonstrate the classic Readers-Writers problem in Operating Systems. It simulates multiple reader and writer threads accessing a shared resource while maintaining data consistency and preventing conflicts.

The project implements three synchronization strategies: **Readers-Preference, Writers-Preference, and Fair FIFO Scheduling**, using Mutexes, Binary Semaphores, and Multithreading. It also includes an unsynchronized mode to demonstrate race conditions, data corruption, and starvation scenarios.

The simulator provides real-time monitoring of active and waiting threads, reading and writing activities, and waiting times. It also generates performance statistics and correctness checks, helping users understand thread synchronization, mutual exclusion, starvation prevention, and concurrent execution. 

## 🔑 Key Concepts Used :

1. Operating Systems: Understanding process and thread synchronization.

2. Multithreading: Running multiple reader and writer threads concurrently.

3. Thread Synchronization: Coordinating access to shared resources.

4. Mutex Locking: Protecting shared variables from concurrent modification.

5. Binary Semaphores: Managing exclusive access to shared resources.

6. Critical Section: Controlling access to shared data during reading and writing.

7. Mutual Exclusion: Ensuring that writers access the resource exclusively.

8. Race Condition: Demonstrating conflicts caused by unsynchronized access.

9. Starvation: Understanding how readers or writers can experience indefinite waiting.

10. Fair FIFO Scheduling: Providing ordered access to prevent starvation.
## ✨ Features :

**🔹 Multithreaded Execution**

Supports multiple reader threads running simultaneously.

Supports multiple writer threads.

Allows configurable numbers of readers and writers.

Simulates concurrent access to shared data resources.

**🔹 Three Synchronization Policies**

1. Readers-Preference (Default Policy)

Allows multiple readers to access shared data simultaneously.

Allows new readers to enter while other readers are already reading.

Ensures writers wait until all active readers finish.

Demonstrates the possibility of writer starvation.

2. Writers-Preference
5. Gives priority to waiting writers.
6. Blocks new readers when a writer is waiting.
7. Prevents continuous reader arrivals from delaying waiting writers.
8. Demonstrates the possibility of reader starvation.

3. Fair FIFO Scheduling
9. Uses a service queue to coordinate access in arrival order.
10. Provides fair access opportunities to readers and writers.
11. Prevents either group from continuously bypassing the other.
12. Demonstrates a starvation-prevention strategy.

**🔹 Race Condition Demonstration**

Includes an unsynchronized execution mode.

Demonstrates concurrent access without proper synchronization.

Detects mutual-exclusion violations.

Checks dirty reads and lost updates.

Demonstrates the importance of thread synchronization.

**🔹 Real-Time Monitoring**

Displays reader and writer activities in real time.

Shows currently active readers.

Displays the number of concurrent readers.

Identifies active writers.

Shows threads waiting for resource access.

Displays operation events with timestamps.

Measures thread waiting times.

**🔹 Performance and Statistics**

Tracks completed reading and writing operations.

Calculates average waiting time.

Calculates maximum waiting time.

Identifies possible starvation situations.

Tracks maximum concurrent readers.

Counts synchronization violations.

Checks dirty reads and lost updates.

Displays the final shared data value.

**🔹 Flexible Configuration**

Configures the number of reader threads.

Configures the number of writer threads.

Allows customization of simulation duration.

Supports multiple synchronization policy selections.

Uses random seeds for repeatable simulation runs.

Provides quiet mode to hide waiting announcements.

Supports disabling colored terminal output.

**🔹 Additional Features**

Developed using the C++20 standard.

Supports Makefile-based compilation and execution.

Provides colored terminal output.

Uses separate random number generators for individual threads.

Includes automated synchronization correctness checks.

Provides multiple demonstration commands for different scenarios.
## 🎯 Project Purpose :

The main purpose of this project is to understand how operating systems manage concurrent access to shared resources.

1. To demonstrate the classic Readers-Writers synchronization problem.

2. To understand how multiple threads execute concurrently.

3. To implement synchronization using Mutexes and Semaphores.

4. To ensure safe reading and exclusive writing of shared data.

5. To demonstrate starvation and different priority-based solutions.

6. To understand race conditions and the importance of mutual exclusion.

7. To explore fair scheduling and verify synchronization correctness through practical simulation.
## 🧠 Concepts Practiced :

(i) Concurrency: Understanding how multiple threads execute simultaneously.

(ii) Synchronization: Coordinating multiple threads accessing shared resources.

(iii) Mutual Exclusion: Preventing conflicting access to critical sections.

(iv) Semaphore Management: Controlling resource access using binary semaphores.

(v) Starvation Prevention: Comparing priority-based scheduling with fair FIFO scheduling.

(vi) Race Condition Analysis: Identifying data inconsistency caused by unsynchronized operations.

(vii) Performance Monitoring: Measuring thread execution, operation counts, and waiting times.
## ▶️ How to Run : 

1. Install GCC (10 or later) and GNU Make on your system.

2. Make sure your system supports C++20.

3. Open the Terminal or VS Code Terminal.

4. Clone the project repository using git clone.

5. Navigate to the project folder.

6. Check the project files using the ls command.

7. Run make to compile the source code.

8. Run make run to start the default simulation.

9. Run make starve to demonstrate writer starvation.

10. Run make writer to demonstrate writers-preference.

11. Run make fair to test fair FIFO scheduling.

12. Run make race to observe race conditions without synchronization.
## 🖼️ Output Short Video :

A short video demonstrating the Readers-Writers Synchronization Simulator, including concurrent execution, synchronization policies, starvation scenarios, and race condition detection.

Video Link : https://drive.google.com/file/d/1xk7aRoTfhAStmv46cChBzEwBFUMGn4ZJ/view?usp=sharing  
## 📚 What I Learned from This Project :

Through this project, I gained practical knowledge of important Operating Systems concepts and their real-world applications.

-> Learned how multithreading works in C++.

-> Understood the importance of thread synchronization.

-> Practiced using Mutexes and Binary Semaphores.

-> Learned how to manage shared resources safely.

-> Understood critical sections and mutual exclusion.

-> Explored Readers-Preference and Writers-Preference synchronization.

-> Learned how starvation occurs and how fair scheduling helps prevent it.

-> Observed race conditions and potential data corruption.

-> Practiced monitoring concurrent thread execution.

-> Improved my understanding of C++20 and Makefile-based project compilation.
## 👨‍💻 Developed By

Project: Readers-Writers Synchronization Simulator
Course: CSE 210 – Operating Systems
Programming Language: C++20
Project Type: Operating Systems / Thread Synchronization

<img width="480" height="122" alt="image" src="https://github.com/user-attachments/assets/77bfe0c3-629e-4091-b1ee-39a848077118" />
