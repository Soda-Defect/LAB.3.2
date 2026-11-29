#pragma once
#include <QStringList>

struct CheckReport {
    QStringList lines;
    int failed = 0;
};
CheckReport runChecks();
