#include "TestSupport.h"
#include <QCoreApplication>

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    return CatalogTests::runTests(argc, argv);
}
