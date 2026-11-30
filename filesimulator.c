
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_NODES 100
#define MAX_NAME 50
#define MAX_CONTENT 1000
#define DISK_BLOCKS 100
#define BLOCK_SIZE 100
#define MAX_FILE_BLOCKS 100

/* Terminal colours */
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define RESET   "\033[0m"

typedef struct {
    int used;
    int isDir;
    int parent;

    char name[MAX_NAME];
    char content[MAX_CONTENT];

    int size;

    int canRead;
    int canWrite;
    int canExecute;

    int method;
    int blockCount;
    int blocks[MAX_FILE_BLOCKS];
    int indexBlock;

} Node;

Node nodes[MAX_NODES];
int disk[DISK_BLOCKS];

/* ---------- BASIC FUNCTIONS ---------- */

void line(void) {
    puts("------------------------------------------------------------");
}

void readLine(char *s, int n) {
    if(fgets(s, n, stdin))
        s[strcspn(s, "\n")] = '\0';
}

int readInt(const char *prompt) {
    char buffer[50];

    printf("%s", prompt);
    readLine(buffer, sizeof(buffer));

    return atoi(buffer);
}

int validDir(int id) {
    return id >= 0 && id < MAX_NODES &&
           nodes[id].used && nodes[id].isDir;
}

int freeNode(void) {
    for(int i = 1; i < MAX_NODES; i++) {
        if(!nodes[i].used)
            return i;
    }

    return -1;
}

int findChild(int parent, const char *name) {
    for(int i = 0; i < MAX_NODES; i++) {
        if(nodes[i].used &&
           nodes[i].parent == parent &&
           strcmp(nodes[i].name, name) == 0)
            return i;
    }

    return -1;
}

/* ---------- DISK MANAGEMENT ---------- */

void freeDisk(int id) {
    for(int b = 0; b < DISK_BLOCKS; b++) {
        if(disk[b] == id + 1)
            disk[b] = 0;
    }

    nodes[id].blockCount = 0;
    nodes[id].method = 0;
    nodes[id].indexBlock = -1;
}

void releaseNode(int id) {
    freeDisk(id);
    memset(&nodes[id], 0, sizeof(Node));
}

/* ---------- SCATTERED BLOCK SELECTION ---------- */

int selectScatteredBlocks(int needed, int chosen[]) {

    int start[DISK_BLOCKS];
    int end[DISK_BLOCKS];

    int regions = 0;
    int b = 0;

    /* Find separate free regions on disk. */
    while(b < DISK_BLOCKS) {

        if(disk[b] == 0) {

            start[regions] = b;

            while(b < DISK_BLOCKS && disk[b] == 0)
                b++;

            end[regions] = b - 1;
            regions++;
        }
        else {
            b++;
        }
    }

    int got = 0;

    /*
       Select blocks from different regions first.
       Then select additional blocks from those regions.
    */
    for(int offset = 0;
        offset < DISK_BLOCKS && got < needed;
        offset++) {

        for(int r = 0; r < regions && got < needed; r++) {

            int position = start[r] + offset;

            if(position <= end[r])
                chosen[got++] = position;
        }
    }

    return got;
}

/* ---------- ALLOCATION METHODS ---------- */

int allocateBlocks(int id, int method, int count) {

    int chosen[MAX_FILE_BLOCKS];
    int got = 0;

    if(count < 1)
        count = 1;

    if(count >= MAX_FILE_BLOCKS)
        return 0;

    /* CONTIGUOUS ALLOCATION */
    if(method == 1) {

        for(int start = 0;
            start + count <= DISK_BLOCKS;
            start++) {

            int available = 1;

            for(int j = 0; j < count; j++) {
                if(disk[start + j] != 0) {
                    available = 0;
                    break;
                }
            }

            if(available) {

                for(int j = 0; j < count; j++)
                    chosen[j] = start + j;

                got = count;
                break;
            }
        }
    }

    /* LINKED ALLOCATION */
    else if(method == 2) {

        got = selectScatteredBlocks(count, chosen);

        if(got != count)
            return 0;
    }

    /* INDEXED ALLOCATION */
    else if(method == 3) {

        /* One extra block is required for the index. */
        got = selectScatteredBlocks(count + 1, chosen);

        if(got != count + 1)
            return 0;

        nodes[id].indexBlock = chosen[0];
    }

    else {
        return 0;
    }

    if(got == 0)
        return 0;

    /* Mark blocks as occupied. */
    for(int j = 0; j < got; j++)
        disk[chosen[j]] = id + 1;

    nodes[id].method = method;
    nodes[id].blockCount = count;

    if(method == 3) {

        for(int j = 0; j < count; j++)
            nodes[id].blocks[j] = chosen[j + 1];
    }
    else {

        for(int j = 0; j < count; j++)
            nodes[id].blocks[j] = chosen[j];
    }

    return 1;
}

/* ---------- STARTUP FRAGMENTATION ---------- */

void createReservedFile(
    int id,
    const char *name,
    int start,
    int length
) {

    memset(&nodes[id], 0, sizeof(Node));

    nodes[id].used = 1;
    nodes[id].isDir = 0;
    nodes[id].parent = 0;

    strcpy(nodes[id].name, name);
    strcpy(nodes[id].content, "Existing disk data");

    nodes[id].size = length * BLOCK_SIZE;

    nodes[id].canRead = 1;
    nodes[id].canWrite = 1;
    nodes[id].canExecute = 0;

    nodes[id].method = 1;
    nodes[id].blockCount = length;
    nodes[id].indexBlock = -1;

    for(int j = 0; j < length; j++) {
        nodes[id].blocks[j] = start + j;
        disk[start + j] = id + 1;
    }
}

void prepareStartupFragmentation(void) {

    /* Starting block and occupied block count. */
    int layout[][2] = {
        {0, 2},
        {5, 3},
        {15, 4},
        {21, 4},
        {35, 5},
        {44, 5},
        {57, 3},
        {68, 3}
    };

    puts("\nPreparing fragmented disk...");

    for(int i = 0; i < 8; i++) {

        int id = freeNode();

        if(id < 0) {
            puts("Disk preparation failed.");
            return;
        }

        char name[MAX_NAME];

        sprintf(name, "Existing%02d.dat", i + 1);

        createReservedFile(
            id,
            name,
            layout[i][0],
            layout[i][1]
        );
    }

    puts("Disk preparation completed.");
    puts("Eight dummy files created with irregular block positions.");
}

/* ---------- CREATE FILE / DIRECTORY ---------- */

void createEntry(int isDir) {

    int parent = readInt("Parent directory ID (0 = root): ");

    if(!validDir(parent)) {
        puts("Invalid directory ID.");
        return;
    }

    char name[MAX_NAME];

    printf("Name: ");
    readLine(name, sizeof(name));

    if(!name[0] || strchr(name, '/') ||
       findChild(parent, name) != -1) {

        puts("Invalid or duplicate name.");
        return;
    }

    int id = freeNode();

    if(id < 0) {
        puts("No free entries available.");
        return;
    }

    memset(&nodes[id], 0, sizeof(Node));

    nodes[id].used = 1;
    nodes[id].isDir = isDir;
    nodes[id].parent = parent;

    strcpy(nodes[id].name, name);

    nodes[id].canRead = 1;
    nodes[id].canWrite = 1;
    nodes[id].canExecute = isDir;
    nodes[id].indexBlock = -1;

    printf("%s created successfully. ID = %d\n",
           isDir ? "Directory" : "File", id);
}

/* ---------- DELETE ---------- */

void deleteEntry(void) {

    int id = readInt("Entry ID to delete: ");

    if(id <= 0 || id >= MAX_NODES || !nodes[id].used) {
        puts("Invalid ID.");
        return;
    }

    if(nodes[id].isDir) {

        for(int i = 1; i < MAX_NODES; i++) {
            if(nodes[i].used && nodes[i].parent == id) {
                puts("Directory is not empty.");
                return;
            }
        }
    }

    releaseNode(id);

    puts("Entry deleted successfully.");
}

/* ---------- RENAME ---------- */

void renameEntry(void) {

    int id = readInt("Entry ID: ");

    if(id <= 0 || id >= MAX_NODES || !nodes[id].used) {
        puts("Invalid ID.");
        return;
    }

    char name[MAX_NAME];

    printf("New name: ");
    readLine(name, sizeof(name));

    if(!name[0] || strchr(name, '/') ||
       (findChild(nodes[id].parent, name) != -1 &&
        findChild(nodes[id].parent, name) != id)) {

        puts("Invalid or duplicate name.");
        return;
    }

    strcpy(nodes[id].name, name);

    puts("Entry renamed successfully.");
}

/* ---------- FILE SELECTION ---------- */

int selectFile(void) {

    int id = readInt("File ID: ");

    if(id <= 0 || id >= MAX_NODES ||
       !nodes[id].used || nodes[id].isDir) {

        puts("Invalid file ID.");
        return -1;
    }

    return id;
}

/* ---------- DISPLAY ALLOCATED BLOCKS ---------- */

void showBlocks(int id) {

    printf("\nAllocated blocks for %s:\n", nodes[id].name);

    if(nodes[id].method == 1) {

        printf("Contiguous blocks: ");

        for(int j = 0; j < nodes[id].blockCount; j++)
            printf("%d ", nodes[id].blocks[j]);

        puts("");
    }

    else if(nodes[id].method == 2) {

        printf("Linked chain: ");

        for(int j = 0; j < nodes[id].blockCount; j++) {

            printf("%d", nodes[id].blocks[j]);

            if(j < nodes[id].blockCount - 1)
                printf(" -> ");
        }

        puts(" -> END");
    }

    else if(nodes[id].method == 3) {

        printf("Index block: %d\n", nodes[id].indexBlock);

        printf("Data blocks stored in index: ");

        for(int j = 0; j < nodes[id].blockCount; j++)
            printf("%d ", nodes[id].blocks[j]);

        puts("");
    }
}

/* ---------- WRITE FILE ---------- */

void writeFile(void) {

    int id = selectFile();

    if(id < 0)
        return;

    if(!nodes[id].canWrite) {
        puts("Write permission denied.");
        return;
    }

    char data[MAX_CONTENT];

    printf("Enter file content (one line): ");
    readLine(data, sizeof(data));

    int method = readInt(
        "Choose allocation: 1. Contiguous  2. Linked  3. Indexed: "
    );

    if(method < 1 || method > 3) {
        puts("Invalid allocation method.");
        return;
    }

    int size = (int)strlen(data);

    int count = (size + BLOCK_SIZE - 1) / BLOCK_SIZE;

    if(count < 1)
        count = 1;

    /* Release previous allocation. */
    freeDisk(id);

    nodes[id].content[0] = '\0';
    nodes[id].size = 0;

    if(!allocateBlocks(id, method, count)) {
        puts("Allocation failed. Not enough suitable free blocks.");
        return;
    }

    strcpy(nodes[id].content, data);
    nodes[id].size = size;

    puts("File written successfully.");

    showBlocks(id);
}

/* ---------- READ FILE ---------- */

void readFile(void) {

    int id = selectFile();

    if(id < 0)
        return;

    if(!nodes[id].canRead) {
        puts("Read permission denied.");
        return;
    }

    printf("\nContent of %s:\n", nodes[id].name);
    puts(nodes[id].content);
}

/* ---------- SEARCH ---------- */

void searchFiles(void) {

    char key[MAX_NAME];

    printf("Enter file name to search: ");
    readLine(key, sizeof(key));

    int found = 0;

    for(int i = 1; i < MAX_NODES; i++) {

        if(nodes[i].used &&
           !nodes[i].isDir &&
           strstr(nodes[i].name, key)) {

            printf("Found: %s | ID: %d | Size: %d bytes\n",
                   nodes[i].name, i, nodes[i].size);

            found = 1;
        }
    }

    if(!found)
        puts("No matching file found.");
}

/* ---------- PERMISSIONS ---------- */

void changePermissions(void) {

    int id = readInt("Entry ID: ");

    if(id <= 0 || id >= MAX_NODES || !nodes[id].used) {
        puts("Invalid ID.");
        return;
    }

    nodes[id].canRead =
        readInt("Allow read? (1 yes / 0 no): ") != 0;

    nodes[id].canWrite =
        readInt("Allow write? (1 yes / 0 no): ") != 0;

    nodes[id].canExecute =
        readInt("Allow execute? (1 yes / 0 no): ") != 0;

    puts("Permissions updated.");
}

/* ---------- LIST DIRECTORY ---------- */

void listDirectory(void) {

    int parent = readInt("Directory ID (0 = root): ");

    if(!validDir(parent)) {
        puts("Invalid directory ID.");
        return;
    }

    line();

    printf("Contents of %s (ID %d)\n",
           parent == 0 ? "ROOT" : nodes[parent].name,
           parent);

    line();

    for(int i = 1; i < MAX_NODES; i++) {

        if(nodes[i].used && nodes[i].parent == parent) {

            printf("ID:%-3d %-20s %-10s",
                   i,
                   nodes[i].name,
                   nodes[i].isDir ? "Directory" : "File");

            if(!nodes[i].isDir) {

                const char *extension = strrchr(nodes[i].name, '.');

                printf(" Size:%-5d Type:%-8s",
                       nodes[i].size,
                       extension ? extension + 1 : "Unknown");

                printf(" Blocks:");

                if(nodes[i].blockCount == 0) {
                    printf(" -");
                }
                else {

                    if(nodes[i].method == 3)
                        printf(" I:%d", nodes[i].indexBlock);

                    for(int j = 0; j < nodes[i].blockCount; j++)
                        printf(" %d", nodes[i].blocks[j]);
                }
            }

            printf(" Permissions:%c%c%c\n",
                   nodes[i].canRead ? 'r' : '-',
                   nodes[i].canWrite ? 'w' : '-',
                   nodes[i].canExecute ? 'x' : '-');
        }
    }

    line();
}

/* ---------- VIEW DISK LAYOUT ---------- */

void viewDisk(void) {

    puts("\nDISK BLOCK LAYOUT");
    printf(GREEN "Green = Free block  " RESET);
    printf(RED "Red = Occupied block\n" RESET);

    line();

    for(int i = 0; i < DISK_BLOCKS; i++) {

        if(disk[i] == 0) {
            printf(GREEN "%02d[--]  " RESET, i);
        }
        else {
            printf(RED "%02d[%02d]  " RESET, i, disk[i]);
        }

        if((i + 1) % 5 == 0)
            puts("");
    }

    line();

    puts("\nAllocation methods:");
    puts("1. Contiguous: Consecutive blocks.");
    puts("2. Linked: Scattered blocks connected in order.");
    puts("3. Indexed: Index block stores data-block locations.");

    puts("\nEach block represents 100 bytes.");
}

/* ---------- MAIN ---------- */

int main(void) {

    memset(nodes, 0, sizeof(nodes));
    memset(disk, 0, sizeof(disk));

    /* Initialize root directory. */
    nodes[0].used = 1;
    nodes[0].isDir = 1;
    nodes[0].parent = -1;

    strcpy(nodes[0].name, "ROOT");

    nodes[0].canRead = 1;
    nodes[0].canWrite = 1;
    nodes[0].canExecute = 1;

    nodes[0].indexBlock = -1;

    /* Prepare fragmented disk automatically. */
    prepareStartupFragmentation();

    int choice;

    do {

        puts("\n========== FILE MANAGEMENT SYSTEM SIMULATOR ==========");
        puts("1. Create file");
        puts("2. Delete file/directory");
        puts("3. Rename entry");
        puts("4. Write file content");
        puts("5. Read file");
        puts("6. Create directory");
        puts("7. List directory");
        puts("8. Search files");
        puts("9. Change permissions");
        puts("10. View disk layout and allocation methods");
        puts("0. Exit");

        choice = readInt("Choose: ");

        switch(choice) {

            case 1:
                createEntry(0);
                break;

            case 2:
                deleteEntry();
                break;

            case 3:
                renameEntry();
                break;

            case 4:
                writeFile();
                break;

            case 5:
                readFile();
                break;

            case 6:
                createEntry(1);
                break;

            case 7:
                listDirectory();
                break;

            case 8:
                searchFiles();
                break;

            case 9:
                changePermissions();
                break;

            case 10:
                viewDisk();
                break;

            case 0:
                puts("Exiting simulator.");
                break;

            default:
                puts("Invalid choice.");
        }

    } while(choice != 0);

    return 0;
}
