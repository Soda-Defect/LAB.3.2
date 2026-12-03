#ifndef INDEXES_H
#define INDEXES_H

#include "catalog/StudentRecord.h"
#include "Dictionary.h"
#include "smart_pointer/ShrdPtr.h"

inline void appendPositions(Positions &result, const Positions &bucket) {
    for (int i = 0; i < bucket.Size(); ++i)
        result.Push(bucket[i]);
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
                bucket->Push(i);
            } else {
                auto bucket = makeShrd<Positions>();
                bucket->Push(i);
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
    DynamicArray<int> positions_;
    ArrayBuffer<Group> groups_;

    int bound(const K &key, bool upper) const {
        int left = 0, right = groups_.Size();
        while (left < right) {
            int mid = left + (right - left) / 2;
            bool before = upper ? !(key < groups_[mid].key) : groups_[mid].key < key;
            if (before) left = mid + 1;
            else right = mid;
        }
        return left;
    }
    Positions collect(int first, int end) const {
        Positions result;
        if (first == end) return result;
        int last = groups_[end - 1].end;
        result.Reserve(last - groups_[first].first);
        for (int i = groups_[first].first; i < last; ++i)
            result.Push(positions_[i]);
        return result;
    }
public:
    template<class KeyOf>
    SortedIndex(const Students &rows, KeyOf keyOf) : positions_(rows.GetSize()) {
        for (int i = 0; i < rows.GetSize(); ++i) positions_[i] = i;
        if (rows.is_empty()) return;
        std::stable_sort(&positions_[0], &positions_[0] + rows.GetSize(), [&](int a, int b) {
            return keyOf(rows[a]) < keyOf(rows[b]);
        });
        for (int i = 0; i < rows.GetSize(); ++i) {
            auto key = keyOf(rows[positions_[i]]);
            if (groups_.Empty() || groups_[groups_.Size() - 1].key != key)
                groups_.Push({key, i, i + 1});
            else
                groups_[groups_.Size() - 1].end = i + 1;
        }
    }
    Positions exact(const K &key) const {
        int i = bound(key, false);
        if (i == groups_.Size() || groups_[i].key != key) return {};
        return collect(i, i + 1);
    }
    Positions range(const K &low, const K &high) const {
        return collect(bound(low, false), bound(high, true));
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