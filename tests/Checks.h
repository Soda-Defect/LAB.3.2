#ifndef CHECKS_H
#define CHECKS_H

#include <QStringList>

struct CheckReport {
    QStringList lines;
    int failed = 0;
};
CheckReport runChecks();

#endif