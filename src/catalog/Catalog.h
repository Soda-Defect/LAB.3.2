#ifndef CATALOG_H
#define CATALOG_H

#include "search/Indexes.h"

class Catalog {
    struct State {
        Students rows;
        StudentIndexes<TreeIndex> tree;
        StudentIndexes<SortedIndex> sorted;
        explicit State(Students data) : rows(std::move(data)), tree(rows), sorted(rows) {}
    };
    UnqPtr<State> state_ = make_unq<State>(Students{});
public:
    const Students &rows() const { return state_->rows; }
    void replace(Students rows);
    void add(const StudentRecord &student);
    Positions search(Method method, const Query &query) const;
};

#endif