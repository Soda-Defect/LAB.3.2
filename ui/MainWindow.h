#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "catalog/Catalog.h"
#include "benchmark/Benchmark.h"

class StudentsModel;
class QLabel;
class QTabWidget;

class MainWindow final : public QMainWindow {
    Catalog catalog_;
    Measurements history_;
    QTabWidget *tabs_;
    StudentsModel *all_;
    StudentsModel *found_;
    QLabel *catalogCount_;
    QLabel *searchCount_;
    QWidget *catalogPage();
    QWidget *searchPage();
    QWidget *benchmarkPage();
    QWidget *testPage();
    void changed();
    void run(const std::function<void()> &action);
public:
    MainWindow();
};

#endif