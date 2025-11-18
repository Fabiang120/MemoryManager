#include "MemoryManager.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sstream>

MemoryManager::MemoryManager(unsigned wordSize, std::function<int(int, void *)> allocator) {
    this->wordSize = wordSize;
    this->allocator = allocator;
    initialized = false;
    memory = nullptr;
    limit = 0;
    first = nullptr;
}

MemoryManager::~MemoryManager() {
    if (initialized) {
        shutdown();
    }
}
void MemoryManager::initialize(size_t numberOfWords) {
    if (numberOfWords == 0|| numberOfWords > 65536) {
        return;
    }
    shutdown();
    memory = malloc(numberOfWords * wordSize);
    limit = numberOfWords * wordSize;
    first = new Hole(0, numberOfWords, memory, false);
    initialized = true;
}

void MemoryManager::shutdown() {
    if (!initialized) {
        return;
    }
    std::free(memory);
    memory = nullptr;
    limit = 0;

    while (first != nullptr) {
        Hole *temp = first;
        first = first->next;
        delete temp;
    }
    initialized = false;
}

void *MemoryManager::allocate(size_t sizeInBytes) {
    if (sizeInBytes == 0 || memory == nullptr) {
        return nullptr;
    }
    size_t numberOfWords = (sizeInBytes + wordSize - 1) / wordSize;
    void *list = getList();
    int holeStartIndex = allocator(numberOfWords, list);
    delete[] static_cast<uint16_t*>(list);
    if (holeStartIndex == -1) {
        return nullptr;
    }
    Hole *current = first;
    while (current != nullptr && current->startIndex != static_cast<size_t>(holeStartIndex)) {
        current = current->next;
    }

    if (current == nullptr) {
        return nullptr;
    }
    size_t allocationStartIndex = current->startIndex;
    current->startIndex += numberOfWords;
    current->size -= numberOfWords;
    if (current->size > 0) {
        Hole* newBlock = new Hole(allocationStartIndex, numberOfWords,
                                  reinterpret_cast<void*>((char*)memory + (allocationStartIndex * wordSize)),
                                  true);
        if (current->previous != nullptr) {
            current->previous->next = newBlock;
            newBlock->previous = current->previous;
        } else {
            first = newBlock;
            newBlock->previous = nullptr;
        }
        newBlock->next = current;
        current->previous = newBlock;
    } else {
        current->isAllocated = true;
    }
    return reinterpret_cast<void*>((char*)memory + (allocationStartIndex * wordSize));
}

void MemoryManager::free(void *address) {
    if (!initialized || address == nullptr) {
        return;
    }
    Hole* blockFreeing = first;
    while (blockFreeing != nullptr && (blockFreeing->located != address || !blockFreeing->isAllocated)) {
        blockFreeing = blockFreeing->next;
    }

    if (blockFreeing == nullptr) {
        return;
    }
    blockFreeing->isAllocated = false;
    bool merged;
    do {
        merged = false;
        if (blockFreeing->previous != nullptr && !blockFreeing->previous->isAllocated) {
            blockFreeing->previous->size += blockFreeing->size;
            blockFreeing->previous->next = blockFreeing->next;
            if (blockFreeing->next != nullptr) {
                blockFreeing->next->previous = blockFreeing->previous;
            }
            Hole* temp = blockFreeing;
            blockFreeing = blockFreeing->previous;
            delete temp;
            merged = true;
        }
        if (blockFreeing->next != nullptr && !blockFreeing->next->isAllocated) {
            blockFreeing->size += blockFreeing->next->size;
            Hole* nextHole = blockFreeing->next;
            blockFreeing->next = nextHole->next;
            if (nextHole->next != nullptr) {
                nextHole->next->previous = blockFreeing;
            }
            delete nextHole;
            merged = true;
        }
    } while (merged);
}

void MemoryManager::setAllocator(std::function<int(int, void *)> allocator) {
    this->allocator = allocator;
}

int MemoryManager::dumpMemoryMap(char *filename) {
    int fd = open(filename, O_RDWR | O_CREAT | O_TRUNC, 0777);
    if (fd == -1) {
        return -1;
    }
    std::ostringstream oss;
    Hole *current = first;
    bool firstInside = true;
    while (current != nullptr) {
        if (!current->isAllocated) {
            if (!firstInside) {
                oss << " - ";
            }
            oss << "[" << current->startIndex << ", " << current->size << "]";
            firstInside = false;
        }
        current = current->next;
    }
    std::string given = oss.str();
    write(fd, given.c_str(), given.length());
    close(fd);
    return 0;
}

void *MemoryManager::getList() {
    if (!initialized) {
        return nullptr;
    }
    int count = 0;
    for (Hole *current = first; current != nullptr; current = current->next) {
        if (!current->isAllocated) {
            count++;
        }
    }
    uint16_t *end = new uint16_t[count * 2 + 1];
    end[0] = static_cast<uint16_t>(count);
    int index = 1;
    for (Hole *current = first; current != nullptr; current = current->next) {
        if (!current->isAllocated) {
            end[index++] = static_cast<uint16_t>(current->startIndex);
            end[index++] = static_cast<uint16_t>(current->size);
        }
    }
    return end;
}

void *MemoryManager::getBitmap() {
    size_t numWords = limit / wordSize;
    size_t bitmapSize = (numWords + 7) / 8;
    uint8_t *bitmap = new uint8_t[bitmapSize + 2];
    memset(bitmap, 0xFF, bitmapSize + 2);
    bitmap[0] = static_cast<uint8_t>(bitmapSize & 0xFF);
    bitmap[1] = static_cast<uint8_t>((bitmapSize >> 8) & 0xFF);
    Hole *current = first;
    while (current != nullptr) {
        for (size_t i = 0; i < current->size; ++i) {
            size_t bits = current->startIndex + i;
            if (current->isAllocated) {
                bitmap[2 + bits / 8] |= (1 << (bits % 8));
            } else {
                bitmap[2 + bits / 8] &= ~(1 << (bits % 8));
            }
        }
        current = current->next;
    }
    size_t extra = numWords % 8;
    if (extra > 0) {
        bitmap[bitmapSize + 1] &= (1 << extra) - 1;
    }
    return bitmap;
}

unsigned MemoryManager::getWordSize() {
    return wordSize;
}

void *MemoryManager::getMemoryStart() {
    return memory;
}

unsigned MemoryManager::getMemoryLimit() {
    return limit;
}
