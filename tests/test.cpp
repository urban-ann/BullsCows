#include <QtTest>
#include "logic.h"

class LogicTest : public QObject {
    Q_OBJECT
private slots:
    void validation() {
        QVERIFY(isValid("0123"));
        QVERIFY(!isValid("1123"));
        QVERIFY(!isValid("123"));
        QVERIFY(!isValid("12a4"));
    }
    void colors() {
        QCOMPARE(score("1234", "1234"), std::string("GGGG"));
        QCOMPARE(score("1234", "4321"), std::string("YYYY"));
        QCOMPARE(score("1234", "1325"), std::string("GYYX"));
        QCOMPARE(score("1234", "5678"), std::string("XXXX"));
    }
    void botFindsNumber() {
        Bot bot;
        std::string guess, marks;
        for (int i = 0; i < 20 && marks != "GGGG"; ++i) {
            guess = bot.next();
            marks = score("9051", guess);
            bot.apply(guess, marks);
        }
        QCOMPARE(guess, std::string("9051"));
    }
};
QTEST_APPLESS_MAIN(LogicTest)
#include "test.moc"
