#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "catalog/StudentRecord.h"
#include <QString>

struct Measurement {
    Method method{};
    QueryKind kind{};
    int students = 0;
    int requests = 0;
    qint64 matches = 0;
    qint64 buildNs = 0;
    qint64 searchNs = 0;
};
using Measurements = DynamicArray<Measurement>;
Measurements compareMethods(const Students &rows, QueryKind kind, int requests);
void saveMeasurements(const Measurements &results, const QString &fileName);

#endif