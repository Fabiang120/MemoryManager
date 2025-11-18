
#ifndef MEMORYMANAGER_MEMORYMANAGERU_H
#define MEMORYMANAGER_MEMORYMANAGERU_H

#include <cstdint>
#include <limits>

int bestFit(int sizeInWords, void *list) {
    uint16_t* holesList = reinterpret_cast<uint16_t*>(list);
    int numHoles = holesList[0];
    int best = -1;
    int min = std::numeric_limits<int>::max();

    for (int i = 1; i <= numHoles * 2; i += 2) {
        int start = holesList[i];
        int size = holesList[i + 1];
        if (size >= sizeInWords && size < min) {
            min = size;
            best = start;
        }
    }

    return best;
}

int worstFit(int sizeInWords, void *list) {
    uint16_t* holesList = reinterpret_cast<uint16_t*>(list);
    int numHoles = holesList[0];
    int worst = -1;
    int max = 0;
    for (int i = 1; i <= numHoles * 2; i += 2) {
        int start = holesList[i];
        int size = holesList[i + 1];
        if (size >= sizeInWords && size > max) {
            max = size;
            worst = start;
        }
    }

    return worst;
}
#endif

