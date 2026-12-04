#ifndef INDEXES_H
#define INDEXES_H

#include "algorithms/StableSort.h"
#include "catalog/StudentRecord.h"
#include "Dictionary.h"
#include "SortedSequence.h"
#include "smart_pointer/ShrdPtr.h"

inline void appendPositions(Positions &result, const Positions &bucket) {
    for (int i = 0; i < bucket.GetSize(); ++i)
        result.push_back(bucket[i]);
}

template<class K>
class TreeIndex {
    TreeDictionary<K, ShrdPtr<Positions>> groups_;
public:
    template<class KeyOf>
    TreeIndex(const Students &rows, KeyOf keyOf) {
        for (int i = 0; i < rows.GetSize(); ++i) {
            const auto key = keyOf(rows[i]);
            const auto *existing = groups_.Find(key);
            if (existing) {
                auto bucket = *existing;
                bucket->push_back(i);
            } else {
                auto bucket = makeShrd<Positions>();
                bucket->push_back(i);
                groups_.Add(key, bucket);
            }
        }
    }
    Positions exact(const K &key) const {
        Positions result;
        if (const auto *bucket = groups_.Find(key))
            appendPositions(result, **bucket);
        return result;
    }
    Positions range(const K &low, const K &high) const {
        Positions result;
        groups_.VisitRange(low, high, [&](const auto &bucket) { appendPositions(result, *bucket); });
        return result;
    }
};

template<class K>
class SortedIndex {
    struct Group {
        K key{};
        int first = 0;
        int end = 0;
    };
    struct GroupLess {
        bool operator()(const Group &left, const Group &right) const {
            return left.key < right.key;
        }
    };

    Positions positions_;
    SortedSequence<Group, GroupLess> groups_;

    Positions collect(int first, int end) const {
        Positions result;
        if (first == end) return result;
        const int start = groups_.Get(first).first;
        const int stop = groups_.Get(end - 1).end;
        result.Reserve(stop - start);
        for (int i = start; i < stop; ++i)
            result.push_back(positions_[i]);
        return result;
    }
public:
    template<class KeyOf>
    SortedIndex(const Students &rows, KeyOf keyOf) : positions_(rows.GetSize()) {
        const int size = rows.GetSize();
        if(size == 0) return;
        for (int i = 0; i <size; ++i)
            positions_[i] = i;
        stableSort(positions_, [&](int a, int b) {
            return keyOf(rows[a]) < keyOf(rows[b]);
        });
        for (int first = 0; first < size;) {
            const auto key = keyOf(rows[positions_[first]]);
            int end = first + 1;
            while(end < size && !(key < keyOf(rows[positions_[end]])))
                ++end;
            groups_.Add({key, first, end});
            first = end;
        }
    }
    Positions exact(const K &key) const {
        const int index = groups_.IndexOf(Group{key});
        if (index == -1) return {};
        return collect(index, index + 1);
    }
    Positions range(const K &low, const K &high) const {
        if (high < low) return {};
        return collect(groups_.LowerBound(Group{low}), groups_.UpperBound(Group{high}));
    }
};

template<template<class> class Index>
class StudentIndexes {
    Index<int> years_;
    Index<GroupKey> groups_;
public:
    explicit StudentIndexes(const Students &rows)
        : years_(rows, [](const StudentRecord &s) { return s.year; }),
          groups_(rows, [](const StudentRecord &s) { return GroupKey{s.year, s.group}; }) {}
    Positions search(const Query &query) const {
        validate(query);
        switch (query.kind) {
        case QueryKind::Year: return years_.exact(query.year);
        case QueryKind::Range: return years_.range(query.year, query.lastYear);
        case QueryKind::Group: return groups_.exact({query.year, query.group});
        }
        throw InvalidArgumentException("Неизвестный тип запроса");
    }
};

#endif