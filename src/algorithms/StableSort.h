#ifndef STABLEMERGESORT_H
#define STABLEMERGESORT_H

#include <utility>
#include "containers/DynamicArray.h"

namespace stable_sort {
template<class T, class Compare>
void sortRange(DynamicArray<T> &values, DynamicArray<T> &buffer, int first, int end, const Compare &less) {
    if (end - first < 2)
        return;

    const int middle = first + (end - first) / 2;
    sortRange(values, buffer, first, middle, less);
    sortRange(values, buffer, middle, end, less);

    if (!less(values[middle], values[middle - 1]))
        return;

    int left = first;
    int right = middle;
    for (int out = first; out < end; ++out) {
        if (right < end && (left == middle || less(values[right], values[left])))
            buffer[out] = values[right++];
        else
            buffer[out] = values[left++];
    }

    for (int i = first; i < end; ++i)
        values[i] = std::move(buffer[i]);
}
}

template<class T, class Compare>
void stableSort(DynamicArray<T> &values, const Compare &less) {
    const int size = values.GetSize();
    if (size < 2)
        return;

    DynamicArray<T> buffer(size);
    stable_sort::sortRange(values, buffer, 0, size, less);
}

#endif