#include "matrix_window.h"

#include <QApplication>
#include <QClipboard>
#include <QComboBox>
#include <QFontDatabase>
#include <QGroupBox>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QPixmap>
#include <QPushButton>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QTabBar>
#include <QTableWidget>
#include <QTest>

#include <cmath>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {
void require(bool condition, const char* message)
{
    if (!condition) throw std::runtime_error(message);
}

struct Fixture {
    MatrixWindow window;

    Fixture()
    {
        window.show();
        QApplication::processEvents();
    }

    template<class T> T* widget(const char* name)
    {
        auto* found = window.findChild<T*>(QString::fromLatin1(name));
        require(found != nullptr, "missing named widget");
        return found;
    }

    void operation(int index)
    {
        widget<QComboBox>("operationInput")->setCurrentIndex(index);
        QApplication::processEvents();
    }

    void click(const char* name)
    {
        QTest::mouseClick(widget<QPushButton>(name), Qt::LeftButton);
        QApplication::processEvents();
    }

    void example(int index)
    {
        operation(index);
        click("exampleButton");
    }

    void input(const char* prefix, int rows, int cols, const std::vector<double>& values)
    {
        const QString name = QString::fromLatin1(prefix);
        widget<QSpinBox>((name + "RowsInput").toLatin1().constData())->setValue(rows);
        widget<QSpinBox>((name + "ColumnsInput").toLatin1().constData())->setValue(cols);
        auto* table = widget<QTableWidget>((name + "Table").toLatin1().constData());
        require(table->rowCount() == rows && table->columnCount() == cols, "input shape");
        require(values.size() == static_cast<std::size_t>(rows * cols), "fixture data size");
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c)
                table->item(r, c)->setText(QString::number(values[static_cast<std::size_t>(r * cols + c)], 'g', 17));
    }

    void result(int rows, int cols, const std::vector<double>& expected)
    {
        auto* table = widget<QTableWidget>("resultTable");
        require(table->isVisible(), "result table visible");
        require(widget<QPushButton>("copyButton")->isEnabled(), "result can be copied");
        require(table->rowCount() == rows && table->columnCount() == cols, "result dimensions");
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                bool valid = false;
                const double actual = table->item(r, c)->text().toDouble(&valid);
                require(valid && std::isfinite(actual), "finite numeric result");
                require(std::abs(actual - expected.at(static_cast<std::size_t>(r * cols + c))) < 1e-10,
                        "result matches independent expected values");
            }
        }
    }

    void error(const QString& expected)
    {
        require(widget<QLabel>("resultLabel")->text().contains(expected), "expected error message");
        require(!widget<QTableWidget>("resultTable")->isVisible(), "no stale result on error");
        require(!widget<QPushButton>("copyButton")->isEnabled(), "no copying stale result");
    }
};
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    if (app.arguments().contains("--dark")) {
        QPalette dark;
        for (const auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
            dark.setColor(group, QPalette::Window, QColor("#202124"));
            dark.setColor(group, QPalette::WindowText, Qt::white);
            dark.setColor(group, QPalette::Base, QColor("#303134"));
            dark.setColor(group, QPalette::Text, Qt::white);
            dark.setColor(group, QPalette::Button, QColor("#303134"));
            dark.setColor(group, QPalette::ButtonText, Qt::white);
        }
        app.setPalette(dark);
    }
#ifdef Q_OS_WIN
    // The offscreen platform does not enumerate Windows desktop fonts.
    const int fontId = QFontDatabase::addApplicationFont(qEnvironmentVariable("WINDIR") + "/Fonts/msyh.ttc");
    if (fontId >= 0) app.setFont(QFont(QFontDatabase::applicationFontFamilies(fontId).first()));
#endif
    int passed = 0;
    int failed = 0;
    const auto check = [&](const char* name, const std::function<void(Fixture&)>& test) {
        try {
            Fixture fixture;
            test(fixture);
            ++passed;
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    };

    check("all sections and matrix text remain readable under the inherited theme", [](Fixture& f) {
        f.example(8); f.click("calculateButton");
        require(f.widget<QGroupBox>("operationPanel")->title().startsWith("01"), "operation section numbered");
        require(f.widget<QGroupBox>("resultPanel")->title().startsWith("03"), "result section numbered");
        require(f.widget<QSplitter>("workspaceSplitter")->orientation() == Qt::Horizontal,
                "input and result separated side by side");
        const auto darkText = [](const QWidget* widget, QPalette::ColorRole role) {
            return widget->palette().color(QPalette::Active, role).lightnessF() < 0.4;
        };
        require(darkText(f.widget<QLabel>("applicationTitle"), QPalette::WindowText), "title has dark text");
        require(darkText(f.widget<QSpinBox>("aRowsInput"), QPalette::Text), "dimensions have dark text");
        require(darkText(f.widget<QComboBox>("operationInput"), QPalette::Text), "operation has dark text");
        const auto renderedWindow = f.window.grab().toImage();
        for (const char* name : {"aTable", "resultTable"}) {
            auto* table = f.widget<QTableWidget>(name);
            require(darkText(table, QPalette::Text), "matrix numbers have dark text");
            const QPoint backgroundPoint = table->viewport()->mapTo(&f.window, QPoint(4, 4));
            require(renderedWindow.pixelColor(backgroundPoint).lightnessF() > 0.8, "matrix background remains light");
        }
    });
    check("empty result guidance is replaced by numeric results", [](Fixture& f) {
        require(f.widget<QLabel>("emptyResultState")->isVisible(), "empty result guidance visible");
        f.example(0); f.click("calculateButton");
        require(f.widget<QLabel>("emptyResultState")->text() == "5", "scalar result is prominent");
        f.example(1); f.click("calculateButton");
        require(!f.widget<QLabel>("emptyResultState")->isVisible(), "guidance hidden for matrix result");
    });

    check("determinant example and clipboard", [](Fixture& f) {
        f.example(0);
        f.click("calculateButton");
        require(f.widget<QLabel>("resultLabel")->text() == "det(A) = 5", "determinant equals 5");
        f.click("copyButton");
        require(QApplication::clipboard()->text() == "5", "copy determinant");
    });
    check("rectangular transpose example", [](Fixture& f) {
        f.example(1); f.click("calculateButton"); f.result(3, 2, {1, 4, 2, 5, 3, 6});
    });
    check("addition example", [](Fixture& f) {
        f.example(2); f.click("calculateButton"); f.result(2, 2, {3, 3, 4, 7});
    });
    check("subtraction example", [](Fixture& f) {
        f.example(3); f.click("calculateButton"); f.result(2, 2, {1, -1, -2, -1});
    });
    check("scalar example", [](Fixture& f) {
        f.example(4); f.click("calculateButton"); f.result(2, 2, {4, 2, 2, 6});
    });
    check("negative fractional scalar", [](Fixture& f) {
        f.example(4); f.widget<QLineEdit>("scalarInput")->setText("-0.5");
        f.click("calculateButton"); f.result(2, 2, {-1, -0.5, -0.5, -1.5});
    });
    check("rectangular multiplication and TSV clipboard", [](Fixture& f) {
        f.example(5); f.click("calculateButton"); f.result(2, 2, {58, 64, 139, 154});
        f.click("copyButton");
        require(QApplication::clipboard()->text() == "58\t64\n139\t154", "copy tab separated matrix");
    });
    check("Gaussian example with pivot exchange", [](Fixture& f) {
        f.example(6); f.click("calculateButton");
        f.result(3, 3, {4, 5, 6, 0, 2, 1, 0, 0, 2.125});
        const QString message = f.widget<QLabel>("resultLabel")->text();
        require(message.contains(QStringLiteral("数值秩 3")), "rank shown");
        require(message.contains(QStringLiteral("换行 2 次")), "exchange count shown");
    });
    check("Gaussian rank deficient rectangular matrix", [](Fixture& f) {
        f.operation(6); f.input("a", 2, 3, {0, 2, 4, 0, 1, 2});
        f.click("calculateButton"); f.result(2, 3, {0, 2, 4, 0, 0, 0});
        require(f.widget<QLabel>("resultLabel")->text().contains(QStringLiteral("数值秩 1")), "rank one");
    });
    check("solve example and residual", [](Fixture& f) {
        f.example(7); f.click("calculateButton"); f.result(2, 1, {1.6, 1.8});
        require(f.widget<QLabel>("resultLabel")->text().contains(QStringLiteral("最大残差")), "residual shown");
    });
    check("pivoted LU shows and copies the selected factor", [](Fixture& f) {
        f.example(8); f.click("calculateButton");
        auto* factors = f.widget<QTabBar>("luFactorInput");
        require(factors->isVisible(), "LU factor selector visible");
        require(!f.widget<QGroupBox>("bPanel")->isVisible(), "LU only uses A");
        f.result(3, 3, {1, 0, 0, 0, 1, 0, 0.25, -0.625, 1});
        QTest::mouseClick(factors, Qt::LeftButton, Qt::NoModifier, factors->tabRect(1).center());
        f.result(3, 3, {4, 5, 6, 0, 2, 1, 0, 0, 2.125});
        QTest::mouseClick(factors, Qt::LeftButton, Qt::NoModifier, factors->tabRect(2).center());
        f.result(3, 3, {0, 0, 1, 1, 0, 0, 0, 1, 0});
        f.click("copyButton");
        require(QApplication::clipboard()->text() == "0\t0\t1\n1\t0\t0\n0\t1\t0", "copies P rather than L or U");
    });
    check("rectangular LU and editing invalidation", [](Fixture& f) {
        f.operation(8); f.input("a", 2, 3, {0, 1, 2, 0, 3, 4}); f.click("calculateButton");
        auto* factors = f.widget<QTabBar>("luFactorInput");
        f.result(2, 2, {1, 0, 1.0 / 3, 1});
        factors->setCurrentIndex(1);
        f.result(2, 3, {0, 3, 4, 0, 0, 2.0 / 3});
        f.widget<QTableWidget>("aTable")->item(0, 0)->setText("1");
        require(!factors->isVisible(), "old factors hidden after editing A");
        factors->setCurrentIndex(2);
        require(!f.widget<QTableWidget>("resultTable")->isVisible(), "stale result cannot be shown");
        require(!f.widget<QPushButton>("copyButton")->isEnabled(), "stale factor cannot be copied");
        f.click("calculateButton");
        f.operation(0);
        require(!factors->isVisible(), "factor selector hidden for other operations");
    });
    check("LU rejects a nonfinite U before displaying any factor", [](Fixture& f) {
        f.operation(8); f.input("a", 2, 2, {1e308, 1e308, 1e308, -1e308});
        f.click("calculateButton"); f.error(QStringLiteral("超出有限数值范围"));
        require(!f.widget<QTabBar>("luFactorInput")->isVisible(), "no partial LU result");
    });
    check("overdetermined consistent system", [](Fixture& f) {
        f.operation(7); f.input("a", 3, 2, {1, 0, 0, 1, 1, 1}); f.input("b", 3, 1, {2, 3, 5});
        f.click("calculateButton"); f.result(2, 1, {2, 3});
    });
    check("no solution", [](Fixture& f) {
        f.operation(7); f.input("a", 2, 2, {1, 1, 2, 2}); f.input("b", 2, 1, {1, 3});
        f.click("calculateButton"); f.error(QStringLiteral("无解"));
    });
    check("infinite solutions", [](Fixture& f) {
        f.operation(7); f.input("a", 2, 2, {1, 1, 2, 2}); f.input("b", 2, 1, {1, 2});
        f.click("calculateButton"); f.error(QStringLiteral("无穷多解"));
    });
    check("determinant requires square matrix", [](Fixture& f) {
        f.input("a", 2, 3, {1, 2, 3, 4, 5, 6}); f.click("calculateButton"); f.error(QStringLiteral("方阵"));
    });
    check("addition shape mismatch", [](Fixture& f) {
        f.example(2); f.widget<QSpinBox>("bRowsInput")->setValue(3);
        f.click("calculateButton"); f.error(QStringLiteral("行数、列数相同"));
    });
    check("subtraction shape mismatch", [](Fixture& f) {
        f.example(3); f.widget<QSpinBox>("bColumnsInput")->setValue(3);
        f.click("calculateButton"); f.error(QStringLiteral("行数、列数相同"));
    });
    check("multiplication shape mismatch", [](Fixture& f) {
        f.example(5); f.widget<QSpinBox>("bRowsInput")->setValue(2);
        f.click("calculateButton"); f.error(QStringLiteral("A 的列数"));
    });
    for (const QString& invalid : {QString("abc"), QString("nan"), QString("inf"), QString("1e999"), QString("")}) {
        const QByteArray name = ("reject cell input: " + invalid).toUtf8();
        check(name.constData(), [&](Fixture& f) {
            f.example(2); auto* a = f.widget<QTableWidget>("aTable");
            a->item(1, 0)->setText(invalid); f.click("calculateButton");
            f.error(QStringLiteral("第 2 行、第 1 列"));
            require(a->currentRow() == 1 && a->currentColumn() == 0, "select invalid cell");
        });
    }
    check("invalid right hand side input", [](Fixture& f) {
        f.example(7); f.widget<QTableWidget>("bTable")->item(0, 0)->setText("abc");
        f.click("calculateButton"); f.error(QStringLiteral("向量 b"));
    });
    check("invalid scalar", [](Fixture& f) {
        f.example(4); f.widget<QLineEdit>("scalarInput")->setText("nan");
        f.click("calculateButton"); f.error(QStringLiteral("标量 k"));
    });
    check("finite input that overflows result", [](Fixture& f) {
        f.operation(4); f.input("a", 1, 1, {1e308}); f.widget<QLineEdit>("scalarInput")->setText("2");
        f.click("calculateButton"); f.error(QStringLiteral("超出有限数值范围"));
    });
    check("scientific notation", [](Fixture& f) {
        f.operation(4); f.input("a", 1, 1, {0});
        f.widget<QTableWidget>("aTable")->item(0, 0)->setText(" -1.25e2 ");
        f.widget<QLineEdit>("scalarInput")->setText("2e-2");
        f.click("calculateButton"); f.result(1, 1, {-2.5});
    });
    check("dimensions synchronize for solve", [](Fixture& f) {
        f.example(7); f.widget<QSpinBox>("aRowsInput")->setValue(4);
        require(f.widget<QTableWidget>("bTable")->rowCount() == 4, "b follows A row count");
        require(f.widget<QTableWidget>("bTable")->columnCount() == 1, "b has one column");
        require(!f.widget<QSpinBox>("bRowsInput")->isEnabled(), "b rows locked");
        require(!f.widget<QSpinBox>("bColumnsInput")->isEnabled(), "b columns locked");
        f.operation(2);
        require(f.widget<QSpinBox>("bColumnsInput")->isEnabled(), "B dimensions editable again");
    });
    check("single input operations hide B", [](Fixture& f) {
        f.example(2); require(f.widget<QGroupBox>("bPanel")->isVisible(), "B visible for addition");
        f.operation(1); require(!f.widget<QGroupBox>("bPanel")->isVisible(), "B hidden for transpose");
        f.operation(4); require(f.widget<QLineEdit>("scalarInput")->isVisible(), "scalar visible");
    });
    check("new cells zero and old cells preserved", [](Fixture& f) {
        f.example(1); f.widget<QSpinBox>("aRowsInput")->setValue(3);
        auto* a = f.widget<QTableWidget>("aTable");
        require(a->item(0, 0)->text() == "1", "old value preserved");
        require(a->item(2, 2)->text() == "0", "new cells initialized");
        require(!a->verticalHeader()->isVisible() && !a->horizontalHeader()->isVisible(),
                "no row or column labels");
        require(!a->showGrid(), "no spreadsheet grid");
        QApplication::processEvents();
        const int width = a->columnWidth(0);
        const int pixels = a->font().pixelSize();
        require(a->viewport()->width() <= a->horizontalHeader()->length(), "matrix fits its contents");
        f.window.resize(1200, 900);
        QApplication::processEvents();
        require(a->columnWidth(0) == width && a->font().pixelSize() == pixels,
                "window resize does not stretch cells or scale numbers");
    });
    check("large matrices scroll inside the input panel", [](Fixture& f) {
        f.input("a", 20, 20, std::vector<double>(400, 0));
        f.window.resize(f.window.minimumSize());
        QApplication::processEvents();
        auto* table = f.widget<QTableWidget>("aTable");
        require(table->horizontalScrollBar()->maximum() > 0, "horizontal overflow scrolls");
        require(table->verticalScrollBar()->maximum() > 0, "vertical overflow scrolls");
        auto* lastCell = table->item(19, 19);
        table->scrollToItem(lastCell);
        require(table->viewport()->rect().intersects(table->visualItemRect(lastCell)),
                "last cell can be reached");
    });
    check("editing invalidates previous result", [](Fixture& f) {
        f.example(2); f.click("calculateButton"); f.result(2, 2, {3, 3, 4, 7});
        f.widget<QTableWidget>("aTable")->item(0, 0)->setText("4");
        require(!f.widget<QPushButton>("copyButton")->isEnabled(), "copy disabled after input change");
        require(!f.widget<QTableWidget>("resultTable")->isVisible(), "old result hidden");
    });
    check("operation and scalar changes invalidate result", [](Fixture& f) {
        f.example(2); f.click("calculateButton"); f.operation(4);
        require(!f.widget<QPushButton>("copyButton")->isEnabled(), "operation invalidates");
        f.click("calculateButton"); f.widget<QLineEdit>("scalarInput")->setText("3");
        require(!f.widget<QPushButton>("copyButton")->isEnabled(), "scalar invalidates");
    });
    check("clear inputs", [](Fixture& f) {
        f.example(2); f.click("calculateButton"); f.click("clearButton");
        for (const auto* name : {"aTable", "bTable"}) {
            auto* table = f.widget<QTableWidget>(name);
            for (int r = 0; r < table->rowCount(); ++r)
                for (int c = 0; c < table->columnCount(); ++c)
                    require(table->item(r, c)->text() == "0", "clear both inputs");
        }
        require(!f.widget<QPushButton>("copyButton")->isEnabled(), "clear invalidates result");
    });
    check("output read only and inputs not modified by calculation", [](Fixture& f) {
        f.example(6); f.click("calculateButton");
        require(f.widget<QTableWidget>("aTable")->item(0, 0)->text() == "0", "input not eliminated in place");
        require(f.widget<QTableWidget>("resultTable")->editTriggers() == QAbstractItemView::NoEditTriggers,
                "read only result");
    });
    check("arrow navigation commits editor and calculation uses latest text", [](Fixture& f) {
        f.example(2); auto* table = f.widget<QTableWidget>("aTable");
        table->setFocus(); table->setCurrentCell(0, 0); table->editItem(table->item(0, 0));
        QApplication::processEvents();
        auto* editor = qobject_cast<QLineEdit*>(QApplication::focusWidget());
        require(editor && table->isAncestorOf(editor), "cell editor active");
        require(editor->alignment().testFlag(Qt::AlignHCenter), "editing stays centered");
        require(editor->font().pixelSize() == table->font().pixelSize(), "editing keeps the same font size");
        editor->setText("12"); QTest::keyClick(editor, Qt::Key_Right); QTest::qWait(10);
        require(table->item(0, 0)->text() == "12", "arrow commits cell");
        require(table->currentColumn() == 1 && table->currentRow() == 0, "arrow changes cell");
        editor = qobject_cast<QLineEdit*>(QApplication::focusWidget());
        require(editor && table->isAncestorOf(editor), "next cell editor active");
        editor->setText("13"); f.click("calculateButton");
        f.result(2, 2, {13, 15, 4, 7});
        require(f.widget<QTableWidget>("resultTable")->font().pixelSize() == table->font().pixelSize(),
                "input and result use the same font size");
    });

    const int screenshotOption = app.arguments().indexOf("--screenshot");
    if (screenshotOption >= 0 && screenshotOption + 1 < argc) {
        Fixture preview;
        preview.example(8);
        preview.click("calculateButton");
        QApplication::processEvents();
        require(preview.window.grab().save(app.arguments().at(screenshotOption + 1)), "save preview");
    }
    std::cout << passed << " GUI checks passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
