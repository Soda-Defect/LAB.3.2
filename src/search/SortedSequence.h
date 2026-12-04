#ifndef SORTEDSEQUENCE_H
#define SORTEDSEQUENCE_H

#include <functional>
#include <type_traits>
#include <utility>
#include "containers/DynamicArray.h"
#include "smart_pointer/UnqPtr.h"

template<class T>
class ISortedSequence {
public:
    virtual ~ISortedSequence() = default;
    virtual int GetLength() const = 0;
    virtual bool GetIsEmpty() const = 0;
    virtual const T &Get(int index) const = 0;
    virtual const T &GetFirst() const = 0;
    virtual const T &GetLast() const = 0;
    virtual int IndexOf(const T &value) const = 0;
    virtual UnqPtr<ISortedSequence<T>> GetSubsequence(int first, int last) const = 0;
    virtual void Add(const T &value) = 0;

    virtual int LowerBound(const T &value) const = 0;
    virtual int UpperBound(const T &value) const = 0;
};

template<class T, class Compare = std::less<T>>
class SortedSequence : public ISortedSequence<T> {
    DynamicArray<T> items_;
    Compare less_;

    int Bound(const T &value, bool upper) const {
        int left = 0;
        int right = GetLength();
        while (left < right) {
            const int middle = left + (right - left) / 2;
            const bool before = upper ? !less_(value, items_[middle]) : less_(items_[middle], value);
            if (before)
                left = middle + 1;
            else
                right = middle;
        }
        return left;
    }

public:
    explicit SortedSequence(Compare less = Compare{}) : less_(std::move(less)) {}

    int GetLength() const override { return items_.GetSize(); }
    bool GetIsEmpty() const override { return items_.is_empty(); }
    const T &Get(int index) const override { return items_.At(index); }
    const T &GetFirst() const override { return Get(0); }
    const T &GetLast() const override { return items_.Back(); }

    int LowerBound(const T &value) const override { return Bound(value, false); }
    int UpperBound(const T &value) const override { return Bound(value, true); }

    int IndexOf(const T &value) const override {
        const int index = LowerBound(value);
        if (index == GetLength() || less_(value, items_[index]))
            return -1;
        return index;
    }

    UnqPtr<ISortedSequence<T>> GetSubsequence(int first, int last) const override {
        if (first < 0 || last < first || last >= GetLength())
            throw IndexOutOFBoundsException("Недопустимые границы подпоследовательности");
        auto result = make_unq<SortedSequence>(less_);
        result->items_.Reserve(last - first + 1);
        for (int i = first; i <= last; ++i)
            result->items_.push_back(items_[i]);
        return result;
    }

    void Add(const T &value) override {
        if (GetIsEmpty() || !less_(value, GetLast())) {
            items_.push_back(value);
            return;
        }
        const int index = UpperBound(value);
        if constexpr (std::is_nothrow_copy_assignable_v<T>) {
            items_.insert(index, value);
        } else {
            auto updated = items_;
            updated.insert(index, value);
            items_ = std::move(updated);
        }
    }
};
#endif