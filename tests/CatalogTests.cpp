#include "CatalogTestData.h"

namespace CatalogTests {
namespace {
TEST(CatalogTests, RejectsInvalidStudents) {
    RecordProperty("description", "Каталог — ошибки ручного ввода и повтор ID");
    Catalog catalog;
    const auto original = sampleStudents();
    catalog.replace(original);
    const struct {
        StudentRecord student;
        const char *error;
    } cases[] = {
        {{0, "А", 2024, "Б"}, "ID должен быть положительным"},
        {{9, " ", 2024, "Б"}, "Заполните ФИО"},
        {{9, "А", 99, "Б"}, "Год поступления должен быть четырёхзначным"},
        {{9, "А", 2024, ""}, "Заполните код группы"},
        {original[1], "ID повторяется"},
    };
    for (const auto &test : cases) {
        SCOPED_TRACE(test.error);
        expectError<InvalidArgumentException>([&] { catalog.add(test.student); }, test.error);
        expectRows(catalog.rows(), original);
    }
}

TEST(CatalogTests, UpdatesIndexesAfterAddition) {
    RecordProperty("description", "Каталог — добавление записи и обновление обоих индексов");
    Catalog catalog;
    auto expected = sampleStudents();
    catalog.replace(expected);
    const StudentRecord student{9, "Новый студент", 2024, "Б"};
    catalog.add(student);
    expected.push_back(student);
    expectRows(catalog.rows(), expected);
    for (auto method : SearchMethods) {
        expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}),
                        {0, 2, 4, 5}, methodName(method) + ". Поиск по году");
        expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "Б"}),
                        {0, 2, 5}, methodName(method) + ". Поиск по году и группе");
    }
}

TEST(CatalogTests, ReportsFirstInvalidRecordAndPreservesCatalog) {
    RecordProperty("description", "Каталог — первая ошибка в исходном порядке и сохранность данных");
    Catalog catalog;
    const auto original = sampleStudents();
    catalog.replace(original);
    auto invalidRows = original;
    invalidRows.push_back(original[0]);
    invalidRows.push_back(original[1]);
    auto expectRejected = [&](const QString &message) {
        SCOPED_TRACE(message.toStdString());
        expectError<InvalidArgumentException>([&] { catalog.replace(invalidRows); }, message);
        expectRows(catalog.rows(), original);
        for (auto method : SearchMethods)
            expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}),
                            {0, 2, 4}, methodName(method) + ". Поиск после отклонения записей");
    };

    expectRejected("Запись 6. ID повторяется");
    invalidRows[1].fullName.clear();
    expectRejected("Запись 2. Заполните ФИО");
    invalidRows[1] = original[1];
    invalidRows[5].group.clear();
    expectRejected("Запись 6. Заполните код группы");
}
}
}
