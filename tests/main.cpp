#include "Checks.h"
#include <QCoreApplication>
#include <iostream>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const auto result = runChecks();
    std::cout << result.lines.join('\n').toStdString() << '\n';
    return result.failed ? 1 : 0;
}
