#include "MainWindow.h"
#include "StudentsModel.h"
#include "csv/Csv.h"
#include <QtWidgets>
#include <QtConcurrent/QtConcurrentRun>
#include <QDir>
#include <QFutureWatcher>
#include <QProcess>
#include <limits>

namespace {
QSpinBox *spin(int min, int max, int value, const char *name) {
    auto *box = new QSpinBox;
    box->setObjectName(name);
    box->setRange(min, max);
    box->setValue(value);
    return box;
}
QComboBox *queryKinds() {
    auto *box = new QComboBox;
    box->addItems({"По году", "Диапазон лет", "Год и группа"});
    return box;
}
QueryKind currentKind(QComboBox *box) {
    return static_cast<QueryKind>(box->currentIndex());
}
QTableView *table(StudentsModel *model, const char *name) {
    auto *view = new QTableView;
    view->setObjectName(name);
    view->setModel(model);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setAlternatingRowColors(true);
    view->setWordWrap(false);
    view->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    view->setColumnWidth(2, 150);
    return view;
}
QPushButton *button(QString title, const char *name) {
    auto *b = new QPushButton(title);
    b->setObjectName(name);
    return b;
}
struct BenchmarkOutcome {
    Measurements results;
    QString error;
};
}

MainWindow::MainWindow() {
    setWindowTitle("Каталог студентов • ЛР-2");
    resize(990, 650);
    tabs_ = new QTabWidget;
    setCentralWidget(tabs_);
    all_ = new StudentsModel(catalog_, true, this);
    found_ = new StudentsModel(catalog_, false, this);
    tabs_->addTab(catalogPage(), "Каталог");
    tabs_->addTab(searchPage(), "Поиск");
    tabs_->addTab(benchmarkPage(), "Сравнение");
    tabs_->addTab(testPage(), "Тесты");
    changed();
}

void MainWindow::run(const std::function<void()> &action) {
    try {
        statusBar()->clearMessage();
        action();
    } catch (const std::exception &error) {
        statusBar()->showMessage("Ошибка. " + QString::fromUtf8(error.what()));
    }
}
void MainWindow::changed() {
    all_->refresh();
    found_->refresh();
    catalogCount_->setText(QString("Записей в каталоге: %1").arg(all_->rowCount()));
    searchCount_->setText("Задайте условия поиска");
}

QWidget *MainWindow::catalogPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *editor = new QGridLayout;
    auto *id = spin(1, std::numeric_limits<int>::max(), 1, "studentId");
    auto *fullName = new QLineEdit;
    fullName->setObjectName("fullName");
    auto *year = spin(1000, 9999, QDate::currentDate().year(), "admissionYear");
    auto *group = new QLineEdit;
    group->setObjectName("groupCode");
    auto *add = button("Добавить", "add");
    const QStringList labels{"ID", "ФИО", "Год поступления", "Группа"};
    for (int i = 0; i < labels.size(); ++i) editor->addWidget(new QLabel(labels[i]), 0, i);
    editor->addWidget(id, 1, 0);
    editor->addWidget(fullName, 1, 1);
    editor->addWidget(year, 1, 2);
    editor->addWidget(group, 1, 3);
    editor->addWidget(add, 1, 4);
    editor->setColumnStretch(1, 2);
    layout->addLayout(editor);
    auto *tools = new QHBoxLayout;
    auto *size = spin(0, 1000000, 1000, "generateSize");
    auto *ordered = new QCheckBox("По возрастанию ключей");
    auto *generate = button("Сгенерировать", "generate");
    auto *load = button("Открыть CSV…", "load");
    auto *save = button("Сохранить CSV…", "save");
    tools->addWidget(new QLabel("Количество"));
    tools->addWidget(size);
    tools->addWidget(ordered);
    tools->addWidget(generate);
    tools->addStretch();
    tools->addWidget(load);
    tools->addWidget(save);
    layout->addLayout(tools);
    catalogCount_ = new QLabel;
    layout->addWidget(catalogCount_);
    layout->addWidget(table(all_, "catalogTable"));
    connect(add, &QPushButton::clicked, this, [=] { run([&] {
        catalog_.add({id->value(), fullName->text().toStdString(), year->value(), group->text().toStdString()});
        changed();
        if (id->value() < id->maximum()) id->setValue(id->value() + 1);
        fullName->clear();
        fullName->setFocus();
    }); });
    connect(generate, &QPushButton::clicked, this, [=] { run([&] {
        catalog_.replace(generateStudents(size->value(), ordered->isChecked(), QRandomGenerator::global()->generate()));
        id->setValue(size->value() + 1);
        changed();
    }); });
    connect(load, &QPushButton::clicked, this, [this] { run([&] {
        auto path = QFileDialog::getOpenFileName(this, "Открыть каталог", {}, "CSV (*.csv);;Все файлы (*)");
        if (!path.isEmpty()) { loadCatalog(catalog_, path); changed(); }
    }); });
    connect(save, &QPushButton::clicked, this, [this] { run([&] {
        auto path = QFileDialog::getSaveFileName(this, "Сохранить каталог", "students.csv", "CSV (*.csv)");
        if (!path.isEmpty()) { saveCatalog(catalog_, path); statusBar()->showMessage("Каталог сохранён"); }
    }); });
    return page;
}

QWidget *MainWindow::searchPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *form = new QHBoxLayout;
    auto *method = new QComboBox;
    method->setObjectName("searchMethod");
    method->addItems({"AVL-дерево", "Двоичный поиск"});
    auto *kind = queryKinds();
    kind->setObjectName("searchKind");
    auto *year = spin(1000, 9999, 2024, "searchYear");
    auto *upper = spin(1000, 9999, 2025, "lastYear");
    auto *to = new QLabel("по");
    auto *group = new QLineEdit;
    group->setObjectName("searchGroup");
    group->setPlaceholderText("Код группы");
    auto *find = button("Найти", "find");
    form->addWidget(method);
    form->addWidget(kind);
    form->addWidget(year);
    form->addWidget(to);
    form->addWidget(upper);
    form->addWidget(group);
    form->addWidget(find);
    form->addStretch();
    layout->addLayout(form);
    searchCount_ = new QLabel;
    layout->addWidget(searchCount_);
    layout->addWidget(table(found_, "resultsTable"));
    auto update = [=] {
        to->setVisible(currentKind(kind) == QueryKind::Range);
        upper->setVisible(currentKind(kind) == QueryKind::Range);
        group->setVisible(currentKind(kind) == QueryKind::Group);
    };
    connect(kind, qOverload<int>(&QComboBox::currentIndexChanged), this, update);
    update();
    connect(find, &QPushButton::clicked, this, [=] { run([&] {
        found_->refresh();
        searchCount_->setText("Задайте условия поиска");
        const auto algorithm = method->currentIndex() == 0 ? Method::Tree : Method::Sorted;
        auto result = catalog_.search(algorithm, {currentKind(kind), year->value(), upper->value(), group->text().toStdString()});
        found_->refresh(std::move(result));
        searchCount_->setText(QString("Найдено записей: %1").arg(found_->rowCount()));
    }); });
    return page;
}

QWidget *MainWindow::benchmarkPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *bar = new QHBoxLayout;
    auto *kind = queryKinds();
    auto *requests = spin(1, 100000, 100, "requests");
    auto *compare = button("Сравнить", "compare");
    auto *save = button("Сохранить замеры…", "exportMeasurements");
    save->setEnabled(false);
    bar->addWidget(kind);
    bar->addWidget(new QLabel("Запросов"));
    bar->addWidget(requests);
    bar->addWidget(compare);
    bar->addStretch();
    bar->addWidget(save);
    layout->addLayout(bar);
    auto *grid = new QTableWidget(0, 7);
    grid->setObjectName("measurements");
    grid->setHorizontalHeaderLabels({"Способ", "Запрос", "Студентов", "Запросов", "Совпадений", "Построение, мс", "Поиск, мс"});
    grid->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    layout->addWidget(grid);
    auto *watcher = new QFutureWatcher<BenchmarkOutcome>(page);
    connect(compare, &QPushButton::clicked, this, [=] { run([&] {
        Students rows(catalog_.rows());
        auto query = currentKind(kind);
        int count = requests->value();
        watcher->setFuture(QtConcurrent::run([rows = std::move(rows), query, count] {
            BenchmarkOutcome outcome;
            try { outcome.results = compareMethods(rows, query, count); }
            catch (const std::exception &e) { outcome.error = QString::fromUtf8(e.what()); }
            return outcome;
        }));
        compare->setEnabled(false);
        compare->setText("Выполняется…");
    }); });
    connect(watcher, &QFutureWatcher<BenchmarkOutcome>::finished, this, [=] {
        compare->setEnabled(true);
        compare->setText("Сравнить");
        run([&] {
            auto outcome = watcher->result();
            if (!outcome.error.isEmpty()) throw OperationException(outcome.error.toStdString());
            for (int i = 0; i < outcome.results.GetSize(); ++i) {
                const auto &r = outcome.results[i];
                history_.push_back(r);
                QStringList values{r.method == Method::Tree ? "AVL-дерево" : "Двоичный поиск",
                    kind->itemText(static_cast<int>(r.kind)), QString::number(r.students),
                    QString::number(r.requests), QString::number(r.matches),
                    QString::number(r.buildNs / 1e6, 'f', 6), QString::number(r.searchNs / 1e6, 'f', 6)};
                int row = grid->rowCount();
                grid->insertRow(row);
                for (int j = 0; j < values.size(); ++j) grid->setItem(row, j, new QTableWidgetItem(values[j]));
            }
            save->setEnabled(true);
        });
    });
    connect(save, &QPushButton::clicked, this, [this] { run([&] {
        auto path = QFileDialog::getSaveFileName(this, "Сохранить замеры", "measurements.csv", "CSV (*.csv)");
        if (!path.isEmpty()) { saveMeasurements(history_, path); statusBar()->showMessage("Замеры сохранены"); }
    }); });
    return page;
}

QWidget *MainWindow::testPage() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    auto *start = button("Запустить тесты", "runTests");
    auto *report = new QPlainTextEdit;
    report->setObjectName("report");
    report->setReadOnly(true);
    layout->addWidget(start, 0, Qt::AlignLeft);
    layout->addWidget(report);
    auto *process = new QProcess(page);
    process->setProgram(QDir(QCoreApplication::applicationDirPath()).filePath(CATALOG_TESTS_FILENAME));
    process->setArguments({QStringLiteral("--gtest_filter=*")});
    process->setProcessChannelMode(QProcess::MergedChannels);
    connect(start, &QPushButton::clicked, page, [=] {
        start->setEnabled(false);
        report->clear();
        process->start();
    });
    connect(process, &QProcess::errorOccurred, page, [=](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            report->setPlainText("Ошибка запуска тестов. " + process->errorString());
            start->setEnabled(true);
        }
    });
    connect(process, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), page,
            [=](int exitCode, QProcess::ExitStatus status) {
        auto output = QString::fromUtf8(process->readAll());
        if (status == QProcess::CrashExit)
            output += "\nОшибка — процесс тестов аварийно завершился.";
        else if (exitCode != 0 && !output.contains("Итог:"))
            output += QString("\nОшибка — код завершения процесса тестов: %1.").arg(exitCode);
        report->setPlainText(output);
        start->setEnabled(true);
    });
    return page;
}
