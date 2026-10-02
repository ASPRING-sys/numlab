#include <QAbstractItemView>
#include <QApplication>
#include <QComboBox>
#include <QEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QString>
#include <QSpinBox>
#include <QStyledItemDelegate>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include "numlab/core/matrix.h"
#include "numlab/linalg/determinant.h"

#include <algorithm>
#include <vector>

using numlab::Matrix;

class MatrixTableWidget final : public QTableWidget
{
public:
    MatrixTableWidget(int rows, int columns, QWidget* parent = nullptr)
        : QTableWidget(rows, columns, parent)
    {
    }

    void prepareCells()
    {
        horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);

        for (int row = 0; row < rowCount(); ++row) {
            for (int column = 0; column < columnCount(); ++column) {
                QTableWidgetItem* cell = item(row, column);
                if (cell == nullptr) {
                    cell = new QTableWidgetItem();
                    setItem(row, column, cell);
                }
                if (cell->text().trimmed().isEmpty()) {
                    cell->setText("0");
                }
                cell->setTextAlignment(Qt::AlignCenter);
            }
        }

        updateCellFont();
    }

protected:
    void resizeEvent(QResizeEvent* event) override
    {
        QTableWidget::resizeEvent(event);
        updateCellFont();
    }

private:
    void updateCellFont()
    {
        if (rowCount() == 0 || columnCount() == 0) {
            return;
        }

        const int cellWidth = viewport()->width() / columnCount();
        const int cellHeight = viewport()->height() / rowCount();
        const int fontPixels = std::clamp(
            std::min(cellWidth, cellHeight) / 4,
            13,
            24);

        if (font().pixelSize() == fontPixels) {
            return;
        }

        QFont cellFont = font();
        cellFont.setPixelSize(fontPixels);
        setFont(cellFont);
    }
};

class ArrowNavigationDelegate final : public QStyledItemDelegate
{
public:
    explicit ArrowNavigationDelegate(QTableWidget* table)
        : QStyledItemDelegate(table), table_(table)
    {
    }

protected:
    bool eventFilter(QObject* editor, QEvent* event) override
    {
        if (event->type() != QEvent::KeyPress) {
            return QStyledItemDelegate::eventFilter(editor, event);
        }

        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        int rowOffset = 0;
        int columnOffset = 0;

        switch (keyEvent->key()) {
        case Qt::Key_Up:
            rowOffset = -1;
            break;
        case Qt::Key_Down:
            rowOffset = 1;
            break;
        case Qt::Key_Left:
            columnOffset = -1;
            break;
        case Qt::Key_Right:
            columnOffset = 1;
            break;
        default:
            return QStyledItemDelegate::eventFilter(editor, event);
        }

        const int targetRow = std::clamp(
            table_->currentRow() + rowOffset,
            0,
            table_->rowCount() - 1);
        const int targetColumn = std::clamp(
            table_->currentColumn() + columnOffset,
            0,
            table_->columnCount() - 1);

        if (targetRow == table_->currentRow()
            && targetColumn == table_->currentColumn()) {
            return true;
        }

        auto* editorWidget = qobject_cast<QWidget*>(editor);
        emit commitData(editorWidget);
        emit closeEditor(editorWidget, QAbstractItemDelegate::NoHint);

        QTimer::singleShot(
            0,
            table_,
            [table = table_, targetRow, targetColumn]() {
                table->setCurrentCell(targetRow, targetColumn);
                table->editItem(table->item(targetRow, targetColumn));
            });

        return true;
    }

private:
    QTableWidget* table_;
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    QWidget window;
    window.setWindowTitle("Matrix Calculator");
    window.resize(800, 600);

    auto* mainLayout = new QVBoxLayout(&window);
    auto* controlLayout = new QHBoxLayout();

    auto* operationLabel = new QLabel("Operation:");
    auto* operationInput = new QComboBox();
    operationInput->addItem("Determinant");
    operationInput->addItem("Transpose");

    auto* rowLabel = new QLabel("Rows:");
    auto* rowInput = new QSpinBox();
    rowInput->setRange(1, 20);
    rowInput->setValue(3);

    auto* colLabel = new QLabel("Columns:");
    auto* colInput = new QSpinBox();
    colInput->setRange(1, 20);
    colInput->setValue(3);

    auto* generateButton = new QPushButton("Generate Matrix");

    controlLayout->addWidget(operationLabel);
    controlLayout->addWidget(operationInput);
    controlLayout->addSpacing(12);
    controlLayout->addWidget(rowLabel);
    controlLayout->addWidget(rowInput);
    controlLayout->addWidget(colLabel);
    controlLayout->addWidget(colInput);
    controlLayout->addWidget(generateButton);
    controlLayout->addStretch();

    auto* matrixTable = new MatrixTableWidget(3, 3);
    matrixTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    matrixTable->verticalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);
    matrixTable->verticalHeader()->hide();
    matrixTable->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    matrixTable->setItemDelegate(new ArrowNavigationDelegate(matrixTable));
    matrixTable->prepareCells();

    mainLayout->addLayout(controlLayout);
    mainLayout->addWidget(matrixTable);

    auto* calculateButton = new QPushButton("Calculate Determinant");
    auto* resultLabel = new QLabel("Result: waiting for input");
    resultLabel->setWordWrap(true);

    auto* resultTable = new MatrixTableWidget(0, 0);
    resultTable->verticalHeader()->hide();
    resultTable->horizontalHeader()->setDefaultAlignment(Qt::AlignCenter);
    resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultTable->setSelectionMode(QAbstractItemView::NoSelection);
    resultTable->hide();

    mainLayout->addWidget(calculateButton);
    mainLayout->addWidget(resultLabel);
    mainLayout->addWidget(resultTable);

    QObject::connect(
        generateButton,
        &QPushButton::clicked,
        [&]() {
            matrixTable->setRowCount(rowInput->value());
            matrixTable->setColumnCount(colInput->value());
            matrixTable->prepareCells();
            resultLabel->setStyleSheet({});
            resultLabel->setText("Result: waiting for input");
            resultTable->hide();
        });

    QObject::connect(
        operationInput,
        &QComboBox::currentIndexChanged,
        [&](int operation) {
            calculateButton->setText(
                operation == 0
                ? "Calculate Determinant"
                : "Transpose Matrix");
            resultLabel->setStyleSheet({});
            resultLabel->setText("Result: waiting for input");
            resultTable->hide();
        });

    QObject::connect(
        calculateButton,
        &QPushButton::clicked,
        [&]() {
            const int rows = matrixTable->rowCount();
            const int cols = matrixTable->columnCount();

            const auto showError = [&](const QString& message) {
                resultTable->hide();
                resultLabel->setStyleSheet("color: #b00020;");
                resultLabel->setText("Error: " + message);
                };

            const bool calculateDeterminant =
                operationInput->currentIndex() == 0;

            if (calculateDeterminant && rows != cols) {
                showError("The determinant is only defined for square matrices.");
                return;
            }

            std::vector<double> values;
            values.reserve(static_cast<std::size_t>(rows * cols));

            for (int row = 0; row < rows; ++row) {
                for (int col = 0; col < cols; ++col) {
                    const QTableWidgetItem* item = matrixTable->item(row, col);

                    if (item == nullptr || item->text().trimmed().isEmpty()) {
                        matrixTable->setCurrentCell(row, col);
                        showError(
                            QString("Cell (%1, %2) is empty.")
                            .arg(row + 1)
                            .arg(col + 1));
                        return;
                    }

                    bool validNumber = false;
                    const double value = item->text().trimmed().toDouble(
                        &validNumber);

                    if (!validNumber) {
                        matrixTable->setCurrentCell(row, col);
                        showError(
                            QString("Cell (%1, %2) is not a valid number.")
                            .arg(row + 1)
                            .arg(col + 1));
                        return;
                    }

                    values.push_back(value);
                }
            }

            Matrix matrix(rows, cols, values);

            if (calculateDeterminant) {
                const std::optional<double> determinant =
                    numlab::linalg::determinant(matrix);

                if (!determinant.has_value()) {
                    showError("The determinant could not be calculated.");
                    return;
                }

                resultTable->hide();
                resultLabel->setStyleSheet(
                    "color: #146c2e; font-weight: bold;");
                resultLabel->setText(
                    "Determinant: "
                    + QString::number(*determinant, 'g', 15));
                return;
            }

            const Matrix transposed = matrix.Transposition();
            resultTable->setRowCount(transposed.rows());
            resultTable->setColumnCount(transposed.columns());
            resultTable->prepareCells();

            for (int row = 0; row < transposed.rows(); ++row) {
                for (int col = 0; col < transposed.columns(); ++col) {
                    resultTable->item(row, col)->setText(
                        QString::number(
                            transposed.data()[
                                row * transposed.columns() + col],
                                'g',
                                15));
                }
            }

            resultLabel->setStyleSheet(
                "color: #146c2e; font-weight: bold;");
            resultLabel->setText("Transposed matrix:");
            resultTable->show();
        });

    window.show();
    return app.exec();
}
