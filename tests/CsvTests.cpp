#include "CatalogTestData.h"
#include "csv/Csv.h"
#include <QTemporaryDir>

namespace CatalogTests {
namespace {
const QByteArray Bom = "\xEF\xBB\xBF";
const QByteArray Header = "id;full_name;admission_year;group_code\r\n";

class CsvFiles {
    QTemporaryDir directory_;

public:
    CsvFiles() {
        if (!directory_.isValid())
            throw std::runtime_error(directory_.errorString().toStdString());
    }

    QString file(const QString &name = QStringLiteral("каталог.csv")) const {
        return directory_.filePath(name);
    }

    QString directory() const { return directory_.path(); }
};

TEST(CsvTests, RoundTripsSpecialCharacters) {
    RecordProperty("description", "CSV — кириллица, кавычки, разделители и переносы строк");
    const CsvFiles files;
    Catalog source;
    auto rows = sampleStudents();
    rows[2].group.insert(0, "\xEF\xBB\xBF");
    rows[4].group = "А;1";
    source.replace(rows);
    saveCatalog(source, files.file());
    const auto bytes = readFile(files.file());
    EXPECT_TRUE(bytes.startsWith(Bom + Header)) << "Ожидался заголовок с UTF-8 BOM и CRLF";
    EXPECT_TRUE(bytes.contains("\"\"")) << "Кавычки внутри поля должны удваиваться";
    EXPECT_TRUE(bytes.contains("\"А;1\"")) << "Значение поля с разделителем должно быть в кавычках";

    Catalog loaded;
    loadCatalog(loaded, files.file());
    expectRows(loaded.rows(), rows);
    for (auto method : SearchMethods) {
        expectPositions(loaded.search(method, {QueryKind::Group, 2024, 2024, "Б"}),
                        {0}, methodName(method) + ". Поиск после чтения CSV");
        expectPositions(loaded.search(method, {QueryKind::Group, 2024, 2024, rows[2].group}),
                        {2}, methodName(method) + ". Поиск группы с U+FEFF внутри файла");
    }
}

TEST(CsvTests, ReadsFileWithoutBomOrFinalLineBreak) {
    RecordProperty("description", "CSV — чтение без BOM и завершающего перевода строки");
    const CsvFiles files;
    saveBytes(files.file(), Header + "7;Иван Петров;2024;А");
    Catalog catalog;
    loadCatalog(catalog, files.file());
    Students expected(1);
    expected[0] = {7, "Иван Петров", 2024, "А"};
    expectRows(catalog.rows(), expected);
}

template<class Exception>
void expectRejectedCsvRecord(const QByteArray &record, const QString &error) {
    const CsvFiles files;
    saveBytes(files.file(), Header + "1;A;2024;G\n" + record);
    Catalog catalog;
    const auto original = sampleStudents();
    catalog.replace(original);
    expectError<Exception>([&] { loadCatalog(catalog, files.file()); }, "Запись 2. " + error);
    expectRows(catalog.rows(), original);
    for (auto method : SearchMethods)
        expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}),
                        {0, 2, 4}, methodName(method) + ". Поиск после ошибки CSV");
}

TEST(CsvTests, RejectsInvalidHeader) {
    RecordProperty("description", "CSV — пустой или неправильный заголовок");
    const CsvFiles files;
    Catalog catalog;
    const auto original = sampleStudents();
    catalog.replace(original);
    saveBytes(files.file(), {});
    expectError<ParseException>([&] { loadCatalog(catalog, files.file()); }, "Отсутствует заголовок CSV");
    expectRows(catalog.rows(), original);
    saveBytes(files.file(), "id;name\n");
    expectError<ParseException>([&] { loadCatalog(catalog, files.file()); }, "Ожидается заголовок");
    expectRows(catalog.rows(), original);
}

TEST(CsvTests, ReportsFileErrors) {
    RecordProperty("description", "CSV — ошибки чтения и записи файла");
    const CsvFiles files;
    Catalog catalog;
    const auto original = sampleStudents();
    catalog.replace(original);
    EXPECT_THROW(loadCatalog(catalog, files.file("missing.csv")), OperationException);
    expectRows(catalog.rows(), original);
    EXPECT_THROW(saveCatalog(catalog, files.directory()), OperationException);
}

TEST(CsvTests, RoundTripsEmptyCatalog) {
    RecordProperty("description", "CSV — сохранение и загрузка пустого каталога");
    const CsvFiles files;
    Catalog catalog;
    saveCatalog(catalog, files.file());
    EXPECT_EQ(readFile(files.file()).toStdString(), (Bom + Header).toStdString());
    catalog.replace(sampleStudents());
    loadCatalog(catalog, files.file());
    EXPECT_EQ(catalog.rows().GetSize(), 0) << "Число записей после загрузки пустого каталога";
    for (auto method : SearchMethods)
        expectPositions(catalog.search(method, {QueryKind::Year, 2024, 2024, {}}),
                        {}, methodName(method) + ". Поиск после загрузки пустого каталога");
}

TEST(CsvTests, RejectsIncompleteRecord) {
    RecordProperty("description", "CSV — в записи меньше четырёх полей");
    expectRejectedCsvRecord<ParseException>("2;B;2020", "Ожидаются четыре поля");
}

TEST(CsvTests, RejectsUnclosedQuote) {
    RecordProperty("description", "CSV — незакрытая кавычка");
    expectRejectedCsvRecord<ParseException>("2;\"B;2020;X", "Незакрытые кавычки");
}

TEST(CsvTests, RejectsTextAfterClosingQuote) {
    RecordProperty("description", "CSV — символ после закрывающей кавычки");
    expectRejectedCsvRecord<ParseException>("2;\"B\"x;2020;X", "Символ после кавычки");
}

TEST(CsvTests, RejectsUnexpectedQuote) {
    RecordProperty("description", "CSV — лишняя кавычка");
    expectRejectedCsvRecord<ParseException>("2;A\"B;2020;X", "Лишняя кавычка");
}

TEST(CsvTests, RejectsInvalidUtf8) {
    RecordProperty("description", "CSV — некорректный UTF-8");
    expectRejectedCsvRecord<ParseException>("2;\xff;2020;X", "Некорректный UTF-8");
}

TEST(CsvTests, RejectsWrongYearLength) {
    RecordProperty("description", "CSV — недопустимая длина поля года");
    expectRejectedCsvRecord<ParseException>("2;B;20;X", "Год должен содержать четыре цифры");
    expectRejectedCsvRecord<ParseException>("2;B;02023;X", "Год должен содержать четыре цифры");
}

TEST(CsvTests, RejectsNegativeId) {
    RecordProperty("description", "CSV — отрицательный ID");
    expectRejectedCsvRecord<ParseException>("-5;B;2020;X", "Некорректное поле ID");
}

TEST(CsvTests, RejectsDuplicateId) {
    RecordProperty("description", "CSV — повторяющийся ID");
    expectRejectedCsvRecord<InvalidArgumentException>("1;B;2023;X", "ID повторяется");
}

TEST(CsvTests, RejectsMissingGroup) {
    RecordProperty("description", "CSV — пустой код группы");
    expectRejectedCsvRecord<InvalidArgumentException>("2;B;2020; ", "Заполните код группы");
}
}
}
