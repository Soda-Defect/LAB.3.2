#ifndef TEST_SUPPORT_H
#define TEST_SUPPORT_H

#include <QString>
#include <gtest/gtest.h>

namespace CatalogTests {
int runTests(int argc, char **argv);

template<class Exception, class Action>
void expectError(Action action, const QString &fragment) {
    try {
        action();
    } catch (const Exception &error) {
        EXPECT_TRUE(QString::fromUtf8(error.what()).contains(fragment))
            << "В сообщении ожидалось «" << fragment.toStdString()
            << "», получено «" << error.what() << "»";
        return;
    }
    ADD_FAILURE() << "Ожидалось исключение с сообщением «" << fragment.toStdString() << "»";
}
}

#endif
