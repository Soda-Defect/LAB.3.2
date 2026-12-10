#include "MainWindow.h"
#include "TestSupport.h"
#include <QtWidgets>
#include <stdexcept>

namespace {
template<class Widget>
Widget &control(MainWindow &window, const char *name) {
    auto *widget = window.findChild<Widget *>(name);
    if (!widget)
        throw std::runtime_error(std::string("Не найден элемент ") + name);
    return *widget;
}

void openTab(MainWindow &window, int index) {
    auto *tabs = window.findChild<QTabWidget *>();
    if (!tabs || index >= tabs->count())
        throw std::runtime_error("Не найдена вкладка " + std::to_string(index));
    tabs->setCurrentIndex(index);
}

void addStudent(MainWindow &window) {
    control<QSpinBox>(window, "studentId").setValue(1);
    control<QLineEdit>(window, "fullName").setText("Иван Петров");
    control<QLineEdit>(window, "groupCode").setText("А");
    control<QSpinBox>(window, "admissionYear").setValue(2024);
    control<QPushButton>(window, "add").click();
}

void searchStudentGroup(MainWindow &window, int method) {
    openTab(window, 1);
    control<QComboBox>(window, "searchMethod").setCurrentIndex(method);
    control<QComboBox>(window, "searchKind").setCurrentIndex(2);
    control<QSpinBox>(window, "searchYear").setValue(2024);
    control<QLineEdit>(window, "searchGroup").setText("А");
    control<QPushButton>(window, "find").click();
}

void generatesStudents(MainWindow &window) {
    openTab(window, 0);
    control<QSpinBox>(window, "generateSize").setValue(40);
    control<QPushButton>(window, "generate").click();
}

bool waitUntilEnabled(const QPushButton &button) {
    QElapsedTimer timer;
    timer.start();
    while (!button.isEnabled() && timer.elapsed() < 5000) {
        QApplication::processEvents();
        QThread::msleep(1);
    }
    return button.isEnabled();
}

TEST(InterfaceTests, RejectsDuplicateId) {
    RecordProperty("description", "Интерфейс — добавление записи и отклонение повторного ID");
    MainWindow window;
    window.show();
    addStudent(window);
    auto *model = control<QTableView>(window, "catalogTable").model();
    ASSERT_EQ(model->rowCount(), 1) << "Число записей после добавления";
    control<QSpinBox>(window, "studentId").setValue(1);
    control<QLineEdit>(window, "fullName").setText("Другая запись");
    control<QPushButton>(window, "add").click();
    EXPECT_EQ(model->rowCount(), 1) << "Число записей после попытки добавить повторный ID";
    EXPECT_EQ(model->index(0, 1).data().toString().toStdString(), "Иван Петров") << "ФИО в каталоге";
    EXPECT_TRUE(window.statusBar()->currentMessage().contains("ID"))
        << window.statusBar()->currentMessage().toStdString();
}

void findsStudent(int method) {
    MainWindow window;
    window.show();
    addStudent(window);
    searchStudentGroup(window, method);
    const auto *model = control<QTableView>(window, "resultsTable").model();
    ASSERT_EQ(model->rowCount(), 1) << "Число записей в результатах поиска";
    EXPECT_EQ(model->index(0, 1).data().toString().toStdString(), "Иван Петров") << "ФИО в результатах";
}

TEST(InterfaceTests, SearchesWithTreeIndex) {
    RecordProperty("description", "Интерфейс — поиск по году и группе через дерево");
    findsStudent(0);
}

TEST(InterfaceTests, SearchesWithSortedIndex) {
    RecordProperty("description", "Интерфейс — поиск по году и группе через массив");
    findsStudent(1);
}

TEST(InterfaceTests, ResetsResultsAfterGeneration) {
    RecordProperty("description", "Интерфейс — генерация и сброс результатов поиска");
    MainWindow window;
    window.show();
    addStudent(window);
    searchStudentGroup(window, 0);
    const auto *results = control<QTableView>(window, "resultsTable").model();
    ASSERT_EQ(results->rowCount(), 1) << "Число найденных записей перед генерацией";
    generatesStudents(window);
    EXPECT_EQ(control<QTableView>(window, "catalogTable").model()->rowCount(), 40) << "Число новых записей";
    EXPECT_EQ(results->rowCount(), 0) << "Число записей в прежнем результате";
}

TEST(InterfaceTests, ShowsMeasurements) {
    RecordProperty("description", "Интерфейс — отображение замеров");
    MainWindow window;
    window.show();
    generatesStudents(window);
    openTab(window, 2);
    auto &compare = control<QPushButton>(window, "compare");
    compare.click();
    ASSERT_TRUE(waitUntilEnabled(compare)) << "Замеры не завершились за 5 секунд";
    const auto &measurements = control<QTableWidget>(window, "measurements");
    EXPECT_EQ(measurements.rowCount(), 2) << "Число строк в таблице замеров";
    EXPECT_TRUE(control<QPushButton>(window, "exportMeasurements").isEnabled());
}

TEST(InterfaceTests, ShowsReportAfterEachRun) {
    RecordProperty("description", "Интерфейс — отчёт после повторного запуска тестов");
    MainWindow window;
    window.show();
    openTab(window, 3);
    auto &start = control<QPushButton>(window, "runTests");
    auto &report = control<QPlainTextEdit>(window, "report");
    for (int attempt : {1, 2}) {
        SCOPED_TRACE("Запуск " + std::to_string(attempt));
        start.click();
        ASSERT_FALSE(start.isEnabled()) << report.toPlainText().toStdString();
        ASSERT_TRUE(waitUntilEnabled(start)) << "Процесс тестов не завершился за 5 секунд";
        const auto text = report.toPlainText();
        EXPECT_TRUE(text.contains("Пройдено —")) << text.toStdString();
        EXPECT_TRUE(text.contains("Итог:")) << text.toStdString();
        EXPECT_FALSE(text.contains("Ошибка —")) << text.toStdString();
    }
}
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    return CatalogTests::runTests(argc, argv);
}
