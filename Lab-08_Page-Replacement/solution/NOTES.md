# OS Lab 8 – Page Replacement and Replacement Policies

This lab focuses on understanding different page replacement techniques by implementing them through some real-life situations. The main idea is to see how different replacement policies decide which item should be removed when the available memory or storage is full.

## Hands-on 1 – Toll Plaza Tag Reader

In this problem, a toll plaza has a small memory that can store a limited number of vehicle IDs.

- If the vehicle ID is already in memory, it is a hit and takes 1 second.
- If it is not present, it is a miss and takes 5 seconds.
- When memory is full, the vehicle ID that was stored earliest is removed.

This is similar to the **FIFO (First In, First Out)** page replacement algorithm.

The program calculates the total time, shows the vehicle IDs remaining in memory, and finds the minimum number of memory slots required to stay within the given time limit.

### Concept Used
**FIFO Page Replacement**

---

## Hands-on 2 – Phone RAM Manager

This problem simulates how a phone manages applications in RAM.

- If an app is already in RAM, it is a warm start and takes 1 second.
- If the app is not in RAM, it is a cold start and takes 4 seconds.
- When RAM is full, the app that has not been used for the longest time is removed.

This is the **LRU (Least Recently Used)** replacement policy.

The program keeps track of the apps in RAM, records which apps were killed, calculates the total time, and displays the recently used apps at the end.

### Concept Used
**LRU Page Replacement**

---

## Hands-on 3 – Mechanic's Tool Belt

Here, a mechanic has a belt that can hold only a fixed number of tools. If the required tool is not on the belt, the mechanic has to make a trip to the van.

Since the mechanic already knows the complete sequence of tools that will be needed during the day, he can look at future requirements and decide which tool should be removed.

The program uses the **Optimal Page Replacement** idea, where the tool whose next use is farthest in the future is removed. If a tool will never be needed again, it is preferred for removal.

The program also calculates how many trips would be required using **LRU** for comparison.

### Concepts Used
**Optimal Page Replacement and LRU**

---

## Hands-on 4 – Offline Music Storage

This problem simulates offline song storage where songs can have different sizes.

If a song is already stored, it is a hit. Otherwise, it is a miss and the song has to be downloaded. If there is not enough storage space, songs are deleted according to the selected replacement policy until enough space is available.

Two policies are compared:

- **FIFO** – removes the song that was downloaded earliest.
- **LRU** – removes the song that has not been played for the longest time.

A song larger than the total storage capacity cannot be stored, so it is streamed instead.

The program compares both policies based on hits, misses, total downloaded data, and the songs remaining in storage.

### Concepts Used
**FIFO and LRU with variable-sized storage**

---

## Files in This Folder

```text
handson1.c   → Toll Plaza Tag Reader
handson2.c   → Phone RAM Manager
handson3.c   → Mechanic's Tool Belt
handson4.c   → Offline Music Storage