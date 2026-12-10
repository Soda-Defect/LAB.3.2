#include "CatalogTestData.h"
#include "benchmark/Benchmark.h"
#include <QTemporaryDir>

namespace CatalogTests {
namespace {
void comparesMethods(QueryKind kind) {
    constexpr int requests = 25;
    const auto rows = sampleStudents();
    const auto results = compareMethods(rows, kind, requests);
    ASSERT_EQ(results.GetSize(), 2) << "Число строк с результатами замеров";
    EXPECT_EQ(results[0].method, Method::Tree) << "Способ поиска в первом замере";
    EXPECT_EQ(results[1].method, Method::Sorted) << "Способ поиска во втором замере";
    EXPECT_EQ(results[0].matches, results[1].matches) << "Число совпадений у двух способов";
    EXPECT_GE(results[0].matches, requests) << "Запрос по данным каталога должен давать совпадение";
    for (int i = 0; i < results.GetSize(); ++i) {
        const auto &result = results[i];
        SCOPED_TRACE(methodName(result.method).toStdString());
        EXPECT_EQ(result.kind, kind) << "Вид запроса";
        EXPECT_EQ(result.students, rows.GetSize()) << "Число студентов";
        EXPECT_EQ(result.requests, requests) << "Число запросов";
        EXPECT_GE(result.buildNs, 0) << "Время построения";
        EXPECT_GE(result.searchNs, 0) << "Время поиска";
    }
}

TEST(BenchmarkTests, ExportsMeasurements) {
    RecordProperty("description", "Замеры — выгрузка в CSV");
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid()) << directory.errorString().toStdString();
    const auto path = directory.filePath("замеры.csv");
    Measurements data;
    data.push_back({Method::Tree, QueryKind::Year, 5, 25, 30, 101, 202});
    data.push_back({Method::Sorted, QueryKind::Group, 5, 25, 28, 303, 404});
    data.push_back({Method::Tree, QueryKind::Range, 5, 25, 42, 505, 606});
    saveMeasurements(data, path);
    const auto expected = "method;query_type;students;requests;matches;build_ns;search_ns\r\n"
                          "tree;year;5;25;30;101;202\r\n"
                          "sorted;year_group;5;25;28;303;404\r\n"
                          "tree;range;5;25;42;505;606\r\n";
    EXPECT_EQ(readFile(path).toStdString(), expected) << "Содержимое CSV замеров";
}

TEST(BenchmarkTests, ComparesYearSearch) {
    RecordProperty("description", "Замеры — поиск по году");
    comparesMethods(QueryKind::Year);
}

TEST(BenchmarkTests, ComparesGroupSearch) {
    RecordProperty("description", "Замеры — поиск по году и группе");
    comparesMethods(QueryKind::Group);
}

TEST(BenchmarkTests, ComparesRangeSearch) {
    RecordProperty("description", "Замеры — поиск по диапазону лет");
    comparesMethods(QueryKind::Range);
}
}
}
