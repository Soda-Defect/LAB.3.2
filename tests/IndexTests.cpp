#include "CatalogTestData.h"
#include <tuple>

namespace CatalogTests {
namespace {
class IndexTests : public testing::TestWithParam<Method> {
protected:
    void describe(const char *scenario) {
        RecordProperty("description", (methodName(GetParam()) + " — " + scenario).toStdString());
    }
};

TEST_P(IndexTests, SearchesEmptyCatalog) {
    describe("пустой каталог");
    const auto method = GetParam();
    Catalog catalog;
    expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}), {}, "По году");
    expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "Б"}), {}, "По году и группе");
    expectPositions(catalog.search(method, {QueryKind::Range, 2022, 2024, {}}), {}, "По диапазону");
}

TEST_P(IndexTests, SearchesByYear) {
    describe("поиск по году");
    const auto method = GetParam();
    Catalog catalog;
    catalog.replace(sampleStudents());
    expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}), {0, 2, 4}, "Год 2024");
    expectPositions(catalog.search(method, {QueryKind::Year, 2023, 2023, {}}), {}, "Отсутствующий год");
}

TEST_P(IndexTests, SearchesByCompositeKey) {
    describe("поиск по году и группе");
    const auto method = GetParam();
    Catalog catalog;
    catalog.replace(sampleStudents());
    expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "Б"}), {0, 2}, "2024, группа Б");
    expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "А"}), {4}, "2024, группа А");
    expectPositions(catalog.search(method, {QueryKind::Group, 2022, 2022, "Б"}), {}, "2022, группа Б");
}

TEST_P(IndexTests, SearchesByRange) {
    describe("поиск по диапазону с включёнными границами");
    const auto method = GetParam();
    Catalog catalog;
    catalog.replace(sampleStudents());
    expectPositions(catalog.search(method, {QueryKind::Range, 2022, 2024, {}}), {1, 0, 2, 4}, "2022–2024");
    expectPositions(catalog.search(method, {QueryKind::Range, 2024, 2024, {}}), {0, 2, 4}, "2024–2024");
    expectPositions(catalog.search(method, {QueryKind::Range, 2023, 2023, {}}), {}, "2023–2023");
    expectPositions(catalog.search(method, {QueryKind::Range, 1000, 9999, {}}), {1, 0, 2, 4, 3}, "1000–9999");
}

TEST_P(IndexTests, RejectsInvalidQueries) {
    describe("ошибки в параметрах запроса");
    const auto method = GetParam();
    Catalog catalog;
    catalog.replace(sampleStudents());
    expectError<InvalidArgumentException>([&] {
        catalog.search(method, {QueryKind::Range, 2024, 2022, {}});
    }, "Проверьте границы диапазона лет");
    expectError<InvalidArgumentException>([&] {
        catalog.search(method, {QueryKind::Year, 99, 99, {}});
    }, "Некорректный год");
    expectError<InvalidArgumentException>([&] {
        catalog.search(method, {QueryKind::Group, 2024, 2024, " "});
    }, "Введите код группы для поиска");
}

void matchesLinearScan(Method method, bool ordered) {
    Catalog catalog;
    const auto rows = generateStudents(450, ordered, 42);
    ASSERT_EQ(rows.GetSize(), 450) << "Число сгенерированных записей";
    if (ordered) {
        for (int i = 1; i < rows.GetSize(); ++i)
            EXPECT_LE(std::tie(rows[i - 1].year, rows[i - 1].group), std::tie(rows[i].year, rows[i].group))
                << "Позиция в сгенерированных записях " << i;
    }
    catalog.replace(rows);
    for (int low = 2014; low <= 2027; ++low) {
        for (int width : {0, 1, 4}) {
            const int high = low + width;
            Positions expected;
            for (int year = low; year <= high; ++year)
                for (int i = 0; i < rows.GetSize(); ++i)
                    if (rows[i].year == year)
                        expected.push_back(i);
            expectPositions(catalog.search(method, {QueryKind::Range, low, high, {}}), expected,
                            QString("Диапазон %1–%2").arg(low).arg(high));
        }
    }
}

TEST_P(IndexTests, MatchesLinearScanOnUnorderedData) {
    describe("сверка с перебором на обычных данных");
    matchesLinearScan(GetParam(), false);
}

TEST_P(IndexTests, MatchesLinearScanOnOrderedData) {
    describe("сверка с перебором на отсортированных данных");
    matchesLinearScan(GetParam(), true);
}

INSTANTIATE_TEST_SUITE_P(SearchMethods, IndexTests, testing::ValuesIn(SearchMethods),
                         [](const testing::TestParamInfo<Method> &info) {
                             return info.param == Method::Tree ? "Tree" : "Sorted";
                         });
}
}
