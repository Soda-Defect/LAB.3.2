#ifndef STUDENTRECORD_H
#define STUDENTRECORD_H

#include <string>
#include <utility>
#include "containers/DynamicArray.h"

struct StudentRecord {
    int id = 0;
    std::string fullName;
    int year = 0;
    std::string group;
};

using Students = DynamicArray<StudentRecord>;
using Positions = DynamicArray<int>;
using GroupKey = std::pair<int, std::string>;

enum class Method { Tree, Sorted };
enum class QueryKind { Year, Range, Group };

struct Query {
    QueryKind kind = QueryKind::Year;
    int year = 2024;
    int lastYear = 2024;
    std::string group;
};

void validate(const StudentRecord &student);
void validate(const Query &query);
Students generateStudents(int count, bool ordered, unsigned seed);

#endif