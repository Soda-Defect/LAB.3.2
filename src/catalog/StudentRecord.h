#ifndef STUDENTRECORD_H
#define STUDENTRECORD_H

#include <QString>
#include <utility>
#include "containers/DynamicArray.h"

struct StudentRecord {
    int id = 0;
    QString fullName;
    int year = 0;
    QString group;
};

using Students = DynamicArray<StudentRecord>;
using Positions = DynamicArray<int>;
using GroupKey = std::pair<int, QString>;

enum class Method { Tree, Sorted };
enum class QueryKind { Year, Range, Group };

struct Query {
    QueryKind kind = QueryKind::Year;
    int year = 2024;
    int lastYear = 2024;
    QString group;
};

void validate(const StudentRecord &student);
void validate(const Query &query);
Students generateStudents(int count, bool ordered, unsigned seed);

#endif