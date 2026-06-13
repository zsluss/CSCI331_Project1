#include <chrono>
#include <iostream>
using namespace std;

/*
Simplified PCB model for performance evaluation:
- PCBs are stored in an array.
- Processes are identified by PCB index.
- Each PCB contains only parent and children.
*/
struct LinkedListNode {
    // Child process index stored in this node.
    int data;
    // Next child in the linked list.
    LinkedListNode* next;
};

struct PCB {
    // Index of the process that created this process.
    int parent;
    // Head pointer to this process's child list.
    LinkedListNode* children;
};

// Maximum number of PCBs in the system
const int MAX_PCBS = 100000;
const int FREE_SLOT = -2;
PCB pcbTable[MAX_PCBS];

struct PCBv2 {
    // Index of this process's parent.
    int parent;
    // Oldest child of this process.
    int first_child;
    // Next sibling that is younger than this process.
    int younger_sibling;
    // Previous sibling that is older than this process.
    int older_sibling;
};

PCBv2 pcbTablev2[MAX_PCBS];

// Initialize all PCBs and create root process 0.
void start() {
    // Reset every slot so all PCBs start as unused.
    for (int i = 0; i < MAX_PCBS; i++) {
        pcbTable[i].parent = FREE_SLOT;
        pcbTable[i].children = nullptr;
    }

    // Process 0 is the only existing process at startup.
    pcbTable[0].parent = -1;
}

void freePCB(int index) {
    // Mark this slot as free and clear its basic fields.
    pcbTable[index].parent = FREE_SLOT;
    pcbTable[index].children = nullptr;
}

void destroySubtree(int p) {
    // Walk through every direct child of p.
    LinkedListNode* cur = pcbTable[p].children;
    while (cur != nullptr) {
        int child = cur->data;
        LinkedListNode* next = cur->next;

        // Recursively destroy child's descendants first.
        destroySubtree(child);
        // Free this list node after child subtree is handled.
        delete cur;
        cur = next;
    }

    // Clear child pointer and release this PCB slot.
    pcbTable[p].children = nullptr;
    freePCB(p);
}
// Create a child process of PCB[p] and return its index, or -1 on failure.
int create(int p) {
    int q = -1;
    // Find the first free PCB slot.
    for (int i = 0; i < MAX_PCBS; i++) {
        if (pcbTable[i].parent == FREE_SLOT) {
            q = i;
            break;
        }
    }

    // No free PCB available.
    if (q == -1) {
        return -1;
    }

    // Initialize the new process PCB.
    pcbTable[q].parent = p;
    pcbTable[q].children = nullptr;

    // Add the new child index to parent's linked list.
    LinkedListNode* node = new LinkedListNode{q, nullptr};
    if (pcbTable[p].children == nullptr) {
        // Parent has no children yet, so this is the first one.
        pcbTable[p].children = node;
    } else {
        // Otherwise append to the end of the child list.
        LinkedListNode* cur = pcbTable[p].children;
        while (cur->next != nullptr) {
            cur = cur->next;
        }
        cur->next = node;
    }

    return q;
}

// Destroy all descendants of PCB[p] recursively (but not PCB[p] itself).
void destroy(int p) {
    // Iterate through all direct children of p.
    LinkedListNode* cur = pcbTable[p].children;
    while (cur != nullptr) {
        int child = cur->data;
        LinkedListNode* next = cur->next;

        // Recursively remove each child's subtree.
        destroySubtree(child);
        // Free this child-list node from parent p.
        delete cur;
        cur = next;
    }

    // p remains alive; only descendants are removed.
    pcbTable[p].children = nullptr;
}

double runV1Once(int createsPerRun) {
    using clock = chrono::high_resolution_clock;

    // Start timing one full Version 1 run.
    auto t0 = clock::now();

    // Reset so only process 0 exists.
    start();

    // Create many children under process 0.
    for (int i = 0; i < createsPerRun; i++) {
        create(0);
    }

    // Destroy all descendants of process 0.
    destroy(0);

    // End timing and return milliseconds.
    auto t1 = clock::now();
    chrono::duration<double, milli> ms = t1 - t0;
    return ms.count();
}

// Initialize Version 2 arrays and create root process 0.
void startv2() {
    for (int i = 0; i < MAX_PCBS; i++) {
        pcbTablev2[i].parent = FREE_SLOT;
        pcbTablev2[i].first_child = -1;
        pcbTablev2[i].younger_sibling = -1;
        pcbTablev2[i].older_sibling = -1;
    }

    pcbTablev2[0].parent = -1;
}

void freePCBv2(int index) {
    pcbTablev2[index].parent = FREE_SLOT;
    pcbTablev2[index].first_child = -1;
    pcbTablev2[index].younger_sibling = -1;
    pcbTablev2[index].older_sibling = -1;
}

// Create a child process for Version 2 and return its index.
int createv2(int p) {
    int q = -1;
    for (int i = 0; i < MAX_PCBS; i++) {
        if (pcbTablev2[i].parent == FREE_SLOT) {
            q = i;
            break;
        }
    }

    if (q == -1) {
        return -1;
    }

    pcbTablev2[q].parent = p;
    pcbTablev2[q].first_child = -1;
    pcbTablev2[q].younger_sibling = -1;
    pcbTablev2[q].older_sibling = -1;

    // Insert child at end of parent's child list.
    if (pcbTablev2[p].first_child == -1) {
        pcbTablev2[p].first_child = q;
    } else {
        int cur = pcbTablev2[p].first_child;
        while (pcbTablev2[cur].younger_sibling != -1) {
            cur = pcbTablev2[cur].younger_sibling;
        }
        pcbTablev2[cur].younger_sibling = q;
        pcbTablev2[q].older_sibling = cur;
    }

    return q;
}

// Recursively destroy a full subtree rooted at p in Version 2.
void destroySubtreev2(int p) {
    int child = pcbTablev2[p].first_child;
    while (child != -1) {
        int next = pcbTablev2[child].younger_sibling;
        destroySubtreev2(child);
        child = next;
    }

    freePCBv2(p);
}

// Destroy all descendants of p in Version 2, but keep p alive.
void destroyv2(int p) {
    int child = pcbTablev2[p].first_child;
    while (child != -1) {
        int next = pcbTablev2[child].younger_sibling;
        destroySubtreev2(child);
        child = next;
    }

    pcbTablev2[p].first_child = -1;
}

double runV2Once(int createsPerRun) {
    using clock = chrono::high_resolution_clock;

    auto t0 = clock::now();

    startv2();
    for (int i = 0; i < createsPerRun; i++) {
        createv2(0);
    }
    destroyv2(0);

    auto t1 = clock::now();
    chrono::duration<double, milli> ms = t1 - t0;
    return ms.count();
}

int main() {
    // How many items to create in each test
    const int createItem = 1000;

    // Run one test pass with 1000 creates.
    double oneRunMsV1 = 0;
    double oneRunMsV2 = 0;
    int runs = 0;
// going to run 5 times and take the average for better results. The results were very inconsistent on single runs
    while (runs < 5) {
        oneRunMsV1 += runV1Once(createItem);
        oneRunMsV2 += runV2Once(createItem);
        runs++;
    }
    cout << "Version 1 ms for 5 runs of " << createItem << " takes: " << oneRunMsV1 << '\n';
    cout << "Version 2 ms for 5 runs of " << createItem << " takes: " << oneRunMsV2 << '\n';

    cout << "V2 compared to V1 (V1/V2): " << (1 -(oneRunMsV1 / oneRunMsV2)) * 100 << "% faster" << '\n';

    return 0;
}