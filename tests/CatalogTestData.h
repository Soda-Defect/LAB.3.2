#ifndef CATALOG_TEST_DATA_H
#define CATALOG_TEST_DATA_H

#include "TestSupport.h"
#include "catalog/Catalog.h"
#include <QFile>
#include <initializer_list>
#include <stdexcept>

namespace CatalogTests {
inline constexpr Method SearchMethods[] = {Method::Tree, Method::Sorted};

inline QString methodName(Method method) {
    return method == Method::Tree ? QStringLiteral("Дерево") : QStringLiteral("Массив");
}

inline Students sampleStudents() {
    Students rows(5);
    rows[0] = {7, "Анна, \"Аня\" Иванова", 2024, "Б"};
    rows[1] = {3, "Илья Орлов", 2022, "А"};
    rows[2] = {8, "Анна, \"Аня\" Иванова", 2024, "Б"};
    rows[3] = {1, "Мария\r\nСидорова", 2025, "А"};
    rows[4] = {2, "Олег Петров", 2024, "А"};
    return rows;
}

inline void expectPositions(const Positions &actual, const Positions &expected, const QString &name) {
    ASSERT_EQ(actual.GetSize(), expected.GetSize()) << name.toStdString() << ". Число найденных записей";
    for (int i = 0; i < expected.GetSize(); ++i)
        EXPECT_EQ(actual[i], expected[i]) << name.toStdString() << ". Позиция в результате " << i;
}

inline void expectPositions(const Positions &actual, std::initializer_list<int> expected,
                            const QString &name) {
    Positions positions;
    for (int position : expected)
        positions.push_back(position);
    expectPositions(actual, positions, name);
}

inline void expectRows(const Students &actual, const Students &expected) {
    ASSERT_EQ(actual.GetSize(), expected.GetSize()) << "Число записей в каталоге";
    for (int i = 0; i < expected.GetSize(); ++i) {
        SCOPED_TRACE("Запись " + std::to_string(i + 1));
        EXPECT_EQ(actual[i].id, expected[i].id) << "ID";
        EXPECT_EQ(actual[i].fullName.toStdString(), expected[i].fullName.toStdString()) << "ФИО";
        EXPECT_EQ(actual[i].year, expected[i].year) << "Год поступления";
        EXPECT_EQ(actual[i].group.toStdString(), expected[i].group.toStdString()) << "Код группы";
    }
}

inline QByteArray readFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        throw std::runtime_error(file.errorString().toStdString());
    const auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        throw std::runtime_error(file.errorString().toStdString());
    return bytes;
}
}

#endif
