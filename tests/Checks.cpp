#include "Checks.h"
#include "benchmark/Benchmark.h"
#include "csv/Csv.h"
#include <QFile>
#include <QTemporaryDir>
#include <functional>

namespace {
void require(bool ok, const char *message) {
    if (!ok) throw OperationException(message);
}

template<class Action>
void expectError(Action action, QString fragment = {}) {
    try {
        action();
    } catch (const TreeException &error) {
        require(QString::fromUtf8(error.what()).contains(fragment), "Неверное сообщение об ошибке");
        return;
    }
    throw OperationException("Ожидалась ошибка");
}

Students sample() {
    Students rows(5);
    rows[0] = {7, "Анна, \"Аня\" Иванова", 2024, "Б"};
    rows[1] = {3, "Илья Орлов", 2022, "А"};
    rows[2] = {8, "Анна, \"Аня\" Иванова", 2024, "Б"};
    rows[3] = {1, "Мария\r\nСидорова", 2025, "А"};
    rows[4] = {2, "Олег Петров", 2024, "А"};
    return rows;
}
void expectPositions(const Positions &actual, std::initializer_list<int> expected) {
    require(actual.GetSize() == int(expected.size()), "Неверное количество записей");
    int i = 0;
    for (int position : expected) require(actual[i++] == position, "Неверная запись или порядок");
}
void sameData(const Students &a, const Students &b) {
    require(a.GetSize() == b.GetSize(), "Изменилось количество записей");
    for (int i = 0; i < a.GetSize(); ++i)
        require(std::tie(a[i].id, a[i].fullName, a[i].year, a[i].group) ==
                std::tie(b[i].id, b[i].fullName, b[i].year, b[i].group), "Изменились данные или порядок");
}
QByteArray readFile(const QString &path) {
    QFile file(path);
    require(file.open(QIODevice::ReadOnly), "Ошибка чтения тестового файла");
    return file.readAll();
}
void searchCases(Method method) {
    Catalog catalog;
    expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}), {});
    catalog.replace(sample());
    expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}), {0, 2, 4});
    expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "Б"}), {0, 2});
    expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "А"}), {4});
    expectPositions(catalog.search(method, {QueryKind::Group, 2022, 2022, "Б"}), {});
    expectPositions(catalog.search(method, {QueryKind::Range, 2022, 2024, {}}), {1, 0, 2, 4});
    expectPositions(catalog.search(method, {QueryKind::Range, 2024, 2024, {}}), {0, 2, 4});
    expectPositions(catalog.search(method, {QueryKind::Range, 2023, 2023, {}}), {});
    expectPositions(catalog.search(method, {QueryKind::Range, 1000, 9999, {}}), {1, 0, 2, 4, 3});
    expectError([&] { catalog.search(method, {QueryKind::Range, 2024, 2022, {}}); });
}
}

CheckReport runChecks() {
    CheckReport report;
    auto check = [&](QString name, const std::function<void()> &test) {
        try { test(); report.lines << "Пройдено — " + name; }
        catch (const std::exception &error) {
            ++report.failed;
            report.lines << "Ошибка — " + name + ". " + QString::fromUtf8(error.what());
        }
    };
    check("Словарь на дереве", [] {
        TreeDictionary<int, int> storage;
        IDictionary<int, int> &d = storage;
        d.Add(2, 20); d.Add(1, 10); d.Add(3, 30);
        require(d.Get(2) == 20 && d.GetCount() == 3 && d.ContainsKey(1), "Ошибка словаря");
        expectError([&] { d.Add(2, 99); });
        d.Remove(2);
        require(d.GetCount() == 2 && d.Get(3) == 30, "Ошибка удаления");
        expectError([&] { d.Get(2); });
        expectError([&] { d.Remove(2); });
    });
    check("Дерево — точный, составной и диапазонный поиск", [] { searchCases(Method::Tree); });
    check("Массив — точный, составной и диапазонный поиск", [] { searchCases(Method::Sorted); });
    check("Ручной ввод и актуальность индексов", [] {
        Catalog catalog;
        auto rows = sample();
        catalog.replace(rows);
        for (auto s : {StudentRecord{0, "А", 2024, "Б"}, StudentRecord{9, " ", 2024, "Б"},
                       StudentRecord{9, "А", 99, "Б"}, StudentRecord{9, "А", 2024, ""}, rows[1]})
            expectError([&] { catalog.add(s); });
        sameData(catalog.rows(), rows);
        catalog.add({9, "Новый студент", 2024, "Б"});
        for (auto method : {Method::Tree, Method::Sorted})
            expectPositions(catalog.search(method, {QueryKind::Group, 2024, 2024, "Б"}), {0, 2, 5});
    });
    check("Первый повторяющийся ID в исходном порядке", [] {
        Catalog catalog;
        const auto original = sample();
        catalog.replace(original);
        auto rows = original;
        rows.push_back(original[0]);
        rows.push_back(original[1]);
        expectError([&] { catalog.replace(rows); }, "Запись 6. ID повторяется");

        rows[1].fullName.clear();
        expectError([&] { catalog.replace(rows); }, "Запись 2. Заполните ФИО");
        rows[1] = original[1];
        rows[5].group.clear();
        expectError([&] { catalog.replace(rows); }, "Запись 6. Заполните код группы");

        sameData(catalog.rows(), original);
        for (auto method : {Method::Tree, Method::Sorted})
            expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}), {0, 2, 4});
    });
    check("Генерация и сверка с прямым перебором", [] {
        for (bool ordered : {false, true}) {
            Catalog catalog;
            auto rows = generateStudents(450, ordered, 42);
            catalog.replace(rows);
            for (int low = 2014; low <= 2027; ++low) {
                for (int width : {0, 1, 4}) {
                    Positions expected;
                    for (int year = low; year <= low + width; ++year)
                        for (int i = 0; i < rows.GetSize(); ++i)
                            if (rows[i].year == year) expected.push_back(i);
                    for (Method method : {Method::Tree, Method::Sorted}) {
                        auto result = catalog.search(method, {QueryKind::Range, low, low + width, {}});
                        require(expected.GetSize() == result.GetSize(), "Пропуск записей");
                        for (int j = 0; j < expected.GetSize(); ++j)
                            require(expected[j] == result[j], "Несовпадение с перебором");
                    }
                }
            }
        }
    });
    QTemporaryDir dir;
    const QString path = dir.filePath("каталог.csv");
    const QByteArray header = "id,full_name,admission_year,group_code\r\n";
    check("CSV — кириллица, кавычки, запятые и переносы строк", [&] {
        require(dir.isValid(), "Не удалось создать временный каталог");
        Catalog before, after;
        auto rows = sample();
        rows[2].group.prepend(QChar(0xfeff));
        before.replace(rows);
        saveCatalog(before, path);
        auto bytes = readFile(path);
        require(bytes.contains("\"\"") && bytes.startsWith(header), "Неверный формат CSV");
        saveBytes(path, QByteArray("\xef\xbb\xbf") + bytes.trimmed());
        loadCatalog(after, path);
        sameData(before.rows(), after.rows());
        expectPositions(after.search(Method::Sorted, {QueryKind::Group, 2024, 2024, "Б"}), {0});
    });
    check("CSV — ошибки файла, номера записей и сохранность каталога", [&] {
        Catalog catalog;
        auto rows = sample();
        catalog.replace(rows);
        for (const QByteArray &bad : QList<QByteArray>{"1,B,2023,X", "2,B,20,X", "2,B,02023,X",
                 "-5,B,2020,X", "2,B,2020", "2,\"B,2020,X", "2,\"B\"x,2020,X",
                 "2,B,2020, ", "2,\xff,2020,X", "2,A\"B,2020,X"}) {
            saveBytes(path, header + "1,A,2024,G\n" + bad);
            expectError([&] { loadCatalog(catalog, path); }, "Запись 2");
            sameData(catalog.rows(), rows);
            expectPositions(catalog.search(Method::Tree, {QueryKind::Year, 2024, 2024, {}}), {0, 2, 4});
        }
        for (const auto &data : {QByteArray{}, QByteArray("id,name\n")}) {
            saveBytes(path, data);
            expectError([&] { loadCatalog(catalog, path); });
            sameData(catalog.rows(), rows);
        }
        expectError([&] { loadCatalog(catalog, dir.filePath("missing.csv")); });
        expectError([&] { saveCatalog(catalog, dir.path()); });
    });
    check("CSV — пустой каталог", [&] {
        Catalog catalog;
        saveCatalog(catalog, path);
        require(readFile(path) == header, "Ожидается только заголовок");
        catalog.replace(sample());
        loadCatalog(catalog, path);
        require(catalog.rows().is_empty(), "Каталог должен быть пуст");
    });
    check("Сравнение методов и выгрузка замеров", [&] {
        for (auto kind : {QueryKind::Year, QueryKind::Group, QueryKind::Range}) {
            auto results = compareMethods(sample(), kind, 25);
            require(results.GetSize() == 2 && results[0].matches == results[1].matches &&
                    results[0].matches >= 25 && results[1].requests == 25, "Ошибка замеров");
            saveMeasurements(results, path);
            auto bytes = readFile(path);
            require(bytes.contains("build_ns,search_ns") && bytes.contains("tree,") &&
                    bytes.contains("sorted,") && bytes.count('\n') == 3, "Ошибка файла замеров");
        }
    });
    int total = report.lines.size();
    report.lines << QString("Итог: %1 из %2 проверок пройдено.").arg(total - report.failed).arg(total);
    return report;
}
