# PriorityInversion

## Table of Contents
- [Introduction](#introduction)
- [Build and Run](#build-and-run)
- [Possible Output](#possible-output)
- [How does this work](#how-does-this-work)

## Introduction

This project demonstrates the concept of priority inversion in multithreading using C++. 

## Build and Run
To clone and run this project, you'll need [Git](https://git-scm.com) and [CMake](https://cmake.org/) installed on your computer. From your command line:

```bash
# Clone this repository
$ git clone https://github.com/Hayk10002/PriorityInversion

# Go into the repository
$ cd PriorityInversion

# Generate the build files
$ cmake -DCMAKE_BUILD_TYPE=Release -S . -B build

# Build the project
$ cmake --build build --config Release

# Then, run the executable generated in the `build` directory.
$ your/path/to/exe/main.exe
```

## Possible Output
```
Running with priority inheritance disabled:
Low  priority task time: 10032106us
High priority task time:     5795us
Running with priority inheritance enabled:
Low  priority task time:  2838274us
High priority task time:  7198072us
```

## How does this work

The program creates three threads with different priorities: low, middle, and high. The low priority thread simulates a low priority task that uses a resource that the high priority thread also needs. The middle priority thread simulates a task that makes the CPU busy. When low priority thread aquires the resource, it blocks the high priority thread from running, causing a delay in the high priority task. But because of the middle priority thread, the low priority thread is not able to finish its task quickly, leading to a situation where the high priority thread is waiting for the low priority thread to finish, which is a classic case of priority inversion.

The solution is to use priority inheritance, which temporarily raises the priority of the low priority thread to that of the high priority when the high priority thread is waiting for the low priority thread to finish. This allows the low priority thread to complete its task faster, reducing the delay for the high priority thread.

In the output above, you can see the difference in execution time for the low and high priority tasks when priority inheritance is enabled versus when it is disabled. When priority inheritance is enabled, the low priority task completes much faster, allowing the high priority task to run sooner and do more work overall.