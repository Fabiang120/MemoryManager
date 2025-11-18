#ifndef MEMORYMANAGER_H
#define MEMORYMANAGER_H

#include <functional>
#include <cstdint>
#include "MemoryManagerU.h"

struct Hole {
    size_t startIndex;
    size_t size;
    void* located;
    bool isAllocated;
    Hole* next;
    Hole* previous;

    Hole(size_t index, size_t size, void* islocated, bool allocated)
            : startIndex(index), size(size), located(islocated), isAllocated(allocated), next(nullptr), previous(nullptr) {}
};

class MemoryManager {
public:
    MemoryManager(unsigned wordSize, std::function<int(int, void *)> allocator);
    ~MemoryManager();
    void initialize(size_t numberOfWords);
    void shutdown();
    void *allocate(size_t sizeInBytes);
    void free(void *address);
    void setAllocator(std::function<int(int, void *)> allocator);
    int dumpMemoryMap(char *filename);
    void *getList();
    void *getBitmap();
    unsigned getWordSize();
    void *getMemoryStart();
    unsigned getMemoryLimit();

private:
    unsigned wordSize;
    std::function<int(int, void *)> allocator;
    unsigned limit;
    void *memory;
    Hole *first;
    bool initialized;
};

#endif

