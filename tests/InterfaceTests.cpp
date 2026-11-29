#include "MainWindow.h"
#include <QtWidgets>
#include <iostream>

template<class Widget>
Widget *control(MainWindow &window, const char *name) {
    auto *widget = window.findChild<Widget *>(name);
    if (!widget) throw OperationException(std::string("Не найден элемент ") + name);
    return widget;
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    try {
        control<QLineEdit>(window, "fullName")->setText("Иван Петров");
        control<QLineEdit>(window, "groupCode")->setText("А");
        control<QSpinBox>(window, "admissionYear")->setValue(2024);
        control<QPushButton>(window, "add")->click();
        control<QSpinBox>(window, "studentId")->setValue(1);
        control<QLineEdit>(window, "fullName")->setText("Другая запись");
        control<QPushButton>(window, "add")->click();
        if (control<QTableView>(window, "catalogTable")->model()->rowCount() != 1 ||
            !window.statusBar()->currentMessage().contains("ID")) return 1;
        window.findChild<QTabWidget *>()->setCurrentIndex(1);
        control<QComboBox>(window, "searchKind")->setCurrentIndex(2);
        control<QLineEdit>(window, "searchGroup")->setText("А");
        for (int method : {0, 1}) {
            control<QComboBox>(window, "searchMethod")->setCurrentIndex(method);
            control<QPushButton>(window, "find")->click();
            auto *model = control<QTableView>(window, "resultsTable")->model();
            if (model->rowCount() != 1 || model->index(0, 1).data().toString() != "Иван Петров") return 2;
        }
        control<QSpinBox>(window, "generateSize")->setValue(40);
        control<QPushButton>(window, "generate")->click();
        if (control<QTableView>(window, "catalogTable")->model()->rowCount() != 40 ||
            control<QTableView>(window, "resultsTable")->model()->rowCount() != 0) return 3;
        control<QPushButton>(window, "compare")->click();
        QElapsedTimer timer;
        timer.start();
        while (!control<QPushButton>(window, "compare")->isEnabled() && timer.elapsed() < 5000) {
            app.processEvents();
            QThread::msleep(1);
        }
        if (control<QTableWidget>(window, "measurements")->rowCount() != 2) return 4;
        control<QPushButton>(window, "runTests")->click();
        const auto report = control<QPlainTextEdit>(window, "report")->toPlainText();
        if (!report.contains("Итог:") || !report.contains("Пройдено") || report.contains("Ошибка —")) return 5;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 6;
    }
    return 0;
}
