#include "Benchmark.h"
#include "csv/Csv.h"
#include <chrono>
#include <random>

using Clock = std::chrono::steady_clock;

static qint64 elapsed(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
}

template<template<class> class Index>
static Measurement measure(const Students &rows, const DynamicArray<Query> &queries, Method method) {
    const auto start = Clock::now();
    StudentIndexes<Index> index(rows);
    const auto built = Clock::now();
    qint64 matches = 0;
    for (int i = 0; i < queries.GetSize(); ++i)
        matches += index.search(queries[i]).GetSize();
    const auto end = Clock::now();
    return {method, queries[0].kind, rows.GetSize(), queries.GetSize(), matches,
            elapsed(start, built), elapsed(built, end)};
}

Measurements compareMethods(const Students &rows, QueryKind kind, int requests) {
    if (requests < 1) throw InvalidArgumentException("Задайте положительное число запросов");
    DynamicArray<Query> queries(requests);
    std::mt19937 random(42);
    std::uniform_int_distribution<int> position(0, std::max(0, rows.GetSize() - 1));
    for (int i = 0; i < requests; ++i) {
        StudentRecord sample = rows.is_empty() ? StudentRecord{1, {}, 2024, "ИВТ-01"} : rows[position(random)];
        queries[i] = {kind, sample.year, std::min(9999, sample.year + 2), sample.group};
    }
    Measurements result;
    result.push_back(measure<TreeIndex>(rows, queries, Method::Tree));
    result.push_back(measure<SortedIndex>(rows, queries, Method::Sorted));
    if (result[0].matches != result[1].matches)
        throw OperationException("Число найденных записей для двух способов различается");
    return result;
}

void saveMeasurements(const Measurements &results, const QString &fileName) {
    QByteArray csv = "method,query_type,students,requests,matches,build_ns,search_ns\r\n";
    for (int i = 0; i < results.GetSize(); ++i) {
        const auto &r = results[i];
        csv += (r.method == Method::Tree ? "tree," : "sorted,");
        switch (r.kind) {
        case QueryKind::Year: csv += "year,"; break;
        case QueryKind::Range: csv += "range,"; break;
        case QueryKind::Group: csv += "year_group,"; break;
        }
        csv += QByteArray::number(r.students) + ',' + QByteArray::number(r.requests) + ',' +
               QByteArray::number(r.matches) + ',' + QByteArray::number(r.buildNs) + ',' +
               QByteArray::number(r.searchNs) + "\r\n";
    }
    saveBytes(fileName, csv);
}
