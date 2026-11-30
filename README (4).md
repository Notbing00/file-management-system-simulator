# File Management System Simulator

A menu-driven simulator, written in C, that shows how an operating system manages files, directories, permissions and disk space. It runs in the terminal and has a colour-coded view of a 100-block disk.

**Course:** Operating Systems, B.Tech CSE, UPES, Dehradun (2026–27)

**Team (Project 5):** Surbhit Srivastava, Vardaan Chaddha, Dia Sharma, Pankaj Singh, Arnav Verma

## Why we built this

File management and disk allocation are hard to picture from theory alone. This project lets you create files, watch blocks being allocated on a disk, and see the difference between allocation methods in practice.

## What it does

- **File operations:** create, delete, rename, write and read files
- **Directories:** create directories, list their contents, and search files by name
- **Permissions:** set read, write and execute permissions per entry, and see access denied when a permission is off
- **Disk layout view:** a 100-block disk shown in the terminal, green for free blocks and red for occupied blocks
- **Three allocation methods:** choose how each new file is stored on disk (see below)
- **Fragmented start:** the disk starts with eight dummy files (`Existing01.dat` to `Existing08.dat`) at irregular positions, so the allocation methods behave differently from the first run

## Disk allocation methods

| Method | How it stores a file |
|---|---|
| **Contiguous** | Finds a run of consecutive free blocks, so the file sits side by side on the disk |
| **Linked** | Takes scattered free blocks and joins them in order into a chain |
| **Indexed** | Reserves one index block that stores the locations of the file's data blocks |

Each block represents 100 bytes. The disk is simulated in memory with arrays, not on a physical disk.

## Menu

```
1. Create file
2. Delete file/directory
3. Rename entry
4. Write file content
5. Read file
6. Create directory
7. List directory
8. Search files
9. Change permissions
10. View disk layout and allocation methods
0. Exit
```

## How it works

Every file and directory is stored as a `Node` structure holding its name, size, parent, permissions, allocation method and block list. A `disk[]` array of 100 entries tracks which blocks are free and which belong to which file. The main menu loops until you choose Exit.

## Tech used

C, GCC, arrays and structures, command-line interface

## Run it

```bash
gcc filesimulator.c -o filesimulator
./filesimulator
```

A terminal that supports colour is needed to see the green and red blocks.

## Limitations

- Data lives in memory only and is not saved after you exit
- Disk allocation is simulated, not performed on a real disk
- Fixed limits: 100 entries, 100 disk blocks, and up to 1000 characters of content per file

## Future scope

- Permanent file storage
- Better disk space management
- A graphical user interface
