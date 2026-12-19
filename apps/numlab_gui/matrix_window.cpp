#include "matrix_window.h"

#include <QAbstractItemDelegate>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPalette>
#include <QPen>
#include <QPushButton>
#include <QScrollBar>
#include <QSizePolicy>
#include <QString>
#include <QStringList>
#include <QSpinBox>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QTabBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QClipboard>
#include <QGroupBox>
#include <QLineEdit>
#include <QSignalBlocker>
#include <QSplitter>

#include "numlab/core/matrix.h"
#include "numlab/linalg/determinant.h"
#include "numlab/linalg/gaussian_elimination.h"
#include "numlab/linalg/solve.h"
#include "numlab/linalg/tolerance.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <exception>
#include <limits>
#include <stdexcept>
#include <vector>

using numlab::Matrix;

namespace {
constexpr int matrixFontPixels = 16;
constexpr int matrixRowHeight = 36;
constexpr int matrixColumnWidth = 76;
constexpr int maxMatrixColumnWidth = 240;
constexpr int bracketMargin = 12;
}

class MatrixTableWidget final : public QTableWidget
{
public:
    MatrixTableWidget(int rows, int columns, QWidget* parent = nullptr)
        : QTableWidget(rows, columns, parent)
    {
        QFont matrixFont = font();
        matrixFont.setPixelSize(matrixFontPixels);
        matrixFont.setBold(false);
        setFont(matrixFont);
        setShowGrid(false);
        setFrameShape(QFrame::NoFrame);
        setWordWrap(false);
        setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
        horizontalHeader()->hide();
        verticalHeader()->hide();
        horizontalHeader()->setSectionResizeMode(QHeaderView::Fixed);
        horizontalHeader()->setDefaultSectionSize(matrixColumnWidth);
        verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
        verticalHeader()->setDefaultSectionSize(matrixRowHeight);
    }

    QSize minimumSizeHint() const override { return {0, 0}; }

    void prepareCells()
    {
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
    }

    void fitColumns()
    {
        const QFontMetrics metrics(font());
        for (int column = 0; column < columnCount(); ++column) {
            int width = matrixColumnWidth;
            for (int row = 0; row < rowCount(); ++row) {
                if (const auto* cell = item(row, column)) {
                    width = std::max(width, metrics.horizontalAdvance(cell->text()) + 24);
                }
            }
            setColumnWidth(column, std::min(width, maxMatrixColumnWidth));
        }
    }
};

class MatrixFrame final : public QWidget
{
public:
    MatrixFrame(int rows, int columns, QWidget* parent)
        : QWidget(parent), table_(new MatrixTableWidget(rows, columns, this))
    {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(bracketMargin, 4, bracketMargin, 4);
        layout->addWidget(table_);
        setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
        connect(table_, &QTableWidget::itemChanged, this, [this] { fitContents(); });
        connect(table_->horizontalScrollBar(), &QScrollBar::rangeChanged, this, [this] { update(); });
    }

    MatrixTableWidget* table() const { return table_; }

    void fitContents()
    {
        table_->fitColumns();
        updateGeometry();
        update();
    }

    QSize sizeHint() const override
    {
        return {table_->horizontalHeader()->length() + 2 * bracketMargin,
                table_->verticalHeader()->length() + 8};
    }

    QSize minimumSizeHint() const override
    {
        return {matrixColumnWidth + 2 * bracketMargin, matrixRowHeight + 8};
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (table_->rowCount() == 0 || table_->columnCount() == 0) return;

        const int top = 5;
        const int bottom = std::max(top, table_->viewport()->height() + 2);
        const int left = 3;
        const int right = width() - 4;
        constexpr int arm = 7;
        QPainter painter(this);
        painter.setPen(QPen(QColor("#50617b"), 1.5));
        const QPoint leftBracket[] = {{left + arm, top}, {left, top},
                                      {left, bottom}, {left + arm, bottom}};
        const QPoint rightBracket[] = {{right - arm, top}, {right, top},
                                       {right, bottom}, {right - arm, bottom}};
        painter.drawPolyline(leftBracket, 4);
        painter.drawPolyline(rightBracket, 4);
    }

private:
    MatrixTableWidget* table_;
};

class ArrowNavigationDelegate final : public QStyledItemDelegate
{
public:
    explicit ArrowNavigationDelegate(QTableWidget* table)
        : QStyledItemDelegate(table), table_(table)
    {
    }

protected:
    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem& option,
                          const QModelIndex&) const override
    {
        auto* editor = new QLineEdit(parent);
        editor->setObjectName("matrixCellEditor");
        editor->setAlignment(Qt::AlignCenter);
        editor->setFont(option.font);
        return editor;
    }

    void updateEditorGeometry(QWidget* editor, const QStyleOptionViewItem& option,
                              const QModelIndex&) const override
    {
        editor->setGeometry(option.rect.adjusted(2, 2, -2, -2));
    }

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

namespace {
enum Operation { Determinant, Transpose, Addition, Subtraction, ScalarProduct,
                 MatrixProduct, Gaussian, Solve, PivotedLU };

QString number(double value)
{
    return QString::number(value, 'g', 15);
}

void requireFiniteResult(const Matrix<double>& matrix)
{
    for (double value : matrix.data()) {
        if (!std::isfinite(value)) throw std::overflow_error("nonfinite result");
    }
}

QString operationHint(int operation)
{
    switch (operation) {
    case Determinant: return QStringLiteral("输入方阵 A，计算 det(A)。");
    case Transpose: return QStringLiteral("交换 A 的行与列，支持矩形矩阵。");
    case Addition: return QStringLiteral("A 与 B 的行数、列数必须相同。");
    case Subtraction: return QStringLiteral("A 与 B 的行数、列数必须相同，结果为 A − B。");
    case ScalarProduct: return QStringLiteral("输入标量 k，计算 A × k；支持小数和负数。");
    case MatrixProduct: return QStringLiteral("A 的列数必须等于 B 的行数，结果为 A × B。");
    case Gaussian: return QStringLiteral("部分主元消元得到行阶梯形，结果不做主元归一化。");
    case Solve: return QStringLiteral("求解 A x = b；b 的行数随 A 同步，支持矩形系数矩阵。");
    case PivotedLU: return QStringLiteral("对 A 做带行交换的 LU 分解，计算后可切换查看 L、U、P。");
    default: return {};
    }
}
}

MatrixWindow::MatrixWindow(QWidget* parent) : QWidget(parent)
{
    setObjectName("numlabWindow");
    setWindowTitle(QStringLiteral("NumLab · 矩阵实验室"));
    resize(1120, 760);
    setMinimumSize(860, 600);

    // The client area uses a complete light palette even with a dark OS theme.
    QPalette light = palette();
    for (const auto group : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        const QColor text(group == QPalette::Disabled ? "#718096" : "#172b4d");
        light.setColor(group, QPalette::Window, QColor("#eef2f7"));
        light.setColor(group, QPalette::WindowText, text);
        light.setColor(group, QPalette::Base, Qt::white);
        light.setColor(group, QPalette::AlternateBase, QColor("#f4f7fc"));
        light.setColor(group, QPalette::Text, text);
        light.setColor(group, QPalette::Button, QColor("#f4f7fc"));
        light.setColor(group, QPalette::ButtonText, text);
        light.setColor(group, QPalette::Highlight, QColor("#dbe8ff"));
        light.setColor(group, QPalette::HighlightedText, QColor("#172b4d"));
        light.setColor(group, QPalette::PlaceholderText, QColor("#66758c"));
    }
    setPalette(light);
    setStyleSheet(QStringLiteral(
        "QWidget#numlabWindow { background: #eef2f7; color: #172b4d; }"
        "QLabel { color: #172b4d; background: transparent; }"
        "QGroupBox { background: #f8faff; color: #172b4d; border: 1px solid #bdcce0;"
        " border-radius: 9px; margin-top: 14px; padding: 16px 10px 10px; font-weight: bold; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 7px; color: #214575; }"
        "QGroupBox#operationPanel { background: #e7effc; border-color: #adc3e5; }"
        "QGroupBox#resultPanel { background: white; border-color: #9fb8d8; }"
        "QLineEdit, QSpinBox, QComboBox { background: white; color: #172b4d;"
        " border: 1px solid #b7c6db; border-radius: 5px; padding: 4px 7px; min-height: 24px; }"
        "QComboBox QAbstractItemView { background: white; color: #172b4d;"
        " selection-background-color: #dbe8ff; selection-color: #172b4d; }"
        "QLineEdit:disabled, QSpinBox:disabled { background: #edf1f7; color: #65758d; }"
        "QPushButton { background: #f8faff; color: #243b5b; border: 1px solid #b7c6db;"
        " border-radius: 5px; padding: 7px 14px; }"
        "QPushButton:hover { background: #e8effb; border-color: #7e9fcf; }"
        "QPushButton:disabled { background: #edf1f7; color: #718096; border-color: #d0d9e5; }"
        "QPushButton#calculateButton { background: #245bdb; color: white;"
        " border: 0; border-radius: 5px; padding: 10px 22px; font-weight: bold; }"
        "QPushButton#calculateButton:hover { background: #194abf; }"
        "QTableWidget { background: transparent; color: #172b4d; border: 0; }"
        "QTableWidget::item:selected { background: #edf3ff; color: #172d4f; }"
        "QLineEdit#matrixCellEditor { background: #edf3ff; color: #172d4f;"
        " border: 1px solid #507de3; border-radius: 4px; padding: 0; }"
        "QTabBar#luFactorInput::tab { background: #f0f3f8; color: #475873;"
        " border: 1px solid #d9e1ee; border-radius: 4px; margin-left: 4px; padding: 4px 12px; }"
        "QTabBar#luFactorInput::tab:selected { background: #eaf1ff; color: #214eaf;"
        " border-color: #a8bef1; font-weight: bold; }"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 14, 18, 14);
    root->setSpacing(14);
    auto* title = new QLabel(QStringLiteral("NumLab  矩阵实验室"), this);
    title->setObjectName("applicationTitle");
    QFont titleFont = title->font();
    titleFont.setPointSize(18);
    titleFont.setBold(true);
    title->setFont(titleFont);
    root->addWidget(title);
    auto* operationBox = new QGroupBox(QStringLiteral("01  选择运算"), this);
    operationBox->setObjectName("operationPanel");
    auto* operationLayout = new QVBoxLayout(operationBox);
    auto* toolbar = new QHBoxLayout();
    toolbar->addWidget(new QLabel(QStringLiteral("运算类型"), operationBox));
    operation_ = new QComboBox(this);
    operation_->setObjectName("operationInput");
    operation_->addItems({QStringLiteral("行列式 det(A)"), QStringLiteral("转置 Aᵀ"),
                         QStringLiteral("矩阵加法 A + B"), QStringLiteral("矩阵减法 A − B"),
                         QStringLiteral("数乘 A × k"), QStringLiteral("矩阵乘法 A × B"),
                         QStringLiteral("高斯消元"), QStringLiteral("方程组 A x = b"),
                         QStringLiteral("LU 分解 PA ≈ LU")});
    operation_->setMinimumWidth(210);
    toolbar->addWidget(operation_);
    auto* example = new QPushButton(QStringLiteral("填入示例"), this);
    example->setObjectName("exampleButton");
    auto* clear = new QPushButton(QStringLiteral("输入清零"), this);
    clear->setObjectName("clearButton");
    toolbar->addStretch();
    toolbar->addWidget(example);
    toolbar->addWidget(clear);
    operationLayout->addLayout(toolbar);
    hint_ = new QLabel(this);
    hint_->setWordWrap(true);
    hint_->setStyleSheet("color: #536078;");
    operationLayout->addWidget(hint_);
    root->addWidget(operationBox);

    auto* workspace = new QSplitter(Qt::Horizontal, this);
    workspace->setObjectName("workspaceSplitter");
    workspace->setChildrenCollapsible(false);
    auto* inputSection = new QWidget(workspace);
    inputSection->setObjectName("inputSection");
    auto* inputLayout = new QVBoxLayout(inputSection);
    inputLayout->setContentsMargins(0, 0, 4, 0);
    auto* inputTitle = new QLabel(QStringLiteral("02  输入矩阵"), inputSection);
    inputTitle->setStyleSheet("color: #214575; font-weight: bold;");
    inputLayout->addWidget(inputTitle);
    auto* splitter = new QSplitter(Qt::Vertical, inputSection);
    a_ = createInput(QStringLiteral("矩阵 A"), "a");
    b_ = createInput(QStringLiteral("矩阵 B"), "b");
    splitter->addWidget(a_.box);
    splitter->addWidget(b_.box);
    splitter->setChildrenCollapsible(false);
    inputLayout->addWidget(splitter, 1);
    scalarPanel_ = new QWidget(this);
    auto* scalarLayout = new QHBoxLayout(scalarPanel_);
    scalarLayout->setContentsMargins(0, 0, 0, 0);
    scalarLayout->addWidget(new QLabel(QStringLiteral("标量 k"), scalarPanel_));
    scalar_ = new QLineEdit("2", scalarPanel_);
    scalar_->setObjectName("scalarInput");
    scalar_->setMaximumWidth(200);
    scalarLayout->addWidget(scalar_);
    scalarLayout->addStretch();
    inputLayout->addWidget(scalarPanel_);

    auto* actions = new QHBoxLayout();
    auto* calculateButton = new QPushButton(QStringLiteral("计算"), this);
    calculateButton->setObjectName("calculateButton");
    copyButton_ = new QPushButton(QStringLiteral("复制结果"), this);
    copyButton_->setObjectName("copyButton");
    actions->addWidget(calculateButton);
    actions->addStretch();
    inputLayout->addLayout(actions);
    auto* resultBox = new QGroupBox(QStringLiteral("03  计算结果"), workspace);
    resultBox->setObjectName("resultPanel");
    auto* resultLayout = new QVBoxLayout(resultBox);
    resultLabel_ = new QLabel(resultBox);
    resultLabel_->setObjectName("resultLabel");
    resultLabel_->setWordWrap(true);
    luFactor_ = new QTabBar(resultBox);
    luFactor_->setObjectName("luFactorInput");
    luFactor_->setAccessibleName(QStringLiteral("选择 LU 分解结果"));
    luFactor_->setExpanding(false);
    luFactor_->setTabToolTip(luFactor_->addTab("L"), QStringLiteral("单位下三角矩阵 L"));
    luFactor_->setTabToolTip(luFactor_->addTab("U"), QStringLiteral("消元结果 U"));
    luFactor_->setTabToolTip(luFactor_->addTab("P"), QStringLiteral("行置换矩阵 P"));
    resultFrame_ = new MatrixFrame(0, 0, resultBox);
    resultTable_ = resultFrame_->table();
    resultTable_->setObjectName("resultTable");
    resultTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultTable_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto* resultHeader = new QHBoxLayout();
    resultHeader->addWidget(resultLabel_, 1);
    resultHeader->addWidget(luFactor_, 0, Qt::AlignTop);
    resultLayout->addLayout(resultHeader);
    emptyState_ = new QLabel(QStringLiteral("等待计算\n\n在左侧填写矩阵，然后点击“计算”。"), resultBox);
    emptyState_->setObjectName("emptyResultState");
    emptyState_->setAlignment(Qt::AlignCenter);
    emptyState_->setWordWrap(true);
    emptyState_->setStyleSheet("color: #66758c;");
    resultLayout->addWidget(emptyState_, 1);
    resultLayout->addWidget(resultFrame_, 1, Qt::AlignCenter);
    auto* resultActions = new QHBoxLayout();
    resultActions->addStretch();
    resultActions->addWidget(copyButton_);
    resultLayout->addLayout(resultActions);
    workspace->addWidget(inputSection);
    workspace->addWidget(resultBox);
    workspace->setStretchFactor(0, 1);
    workspace->setStretchFactor(1, 1);
    workspace->setSizes({520, 520});
    root->addWidget(workspace, 1);
    connect(operation_, &QComboBox::currentIndexChanged, this, [this] { updateOperation(); });
    connect(example, &QPushButton::clicked, this, [this] { loadExample(); });
    connect(calculateButton, &QPushButton::clicked, this, [this] { calculate(); });
    connect(luFactor_, &QTabBar::currentChanged, this, [this] { showLUFactor(); });
    connect(scalar_, &QLineEdit::textChanged, this, [this] { resetResult(); });
    connect(copyButton_, &QPushButton::clicked, this, [this] {
        QApplication::clipboard()->setText(resultText_);
    });
    connect(clear, &QPushButton::clicked, this, [this] {
        for (auto* frame : {a_.frame, b_.frame}) {
            auto* table = frame->table();
            const QSignalBlocker blocker(table);
            for (int r = 0; r < table->rowCount(); ++r)
                for (int c = 0; c < table->columnCount(); ++c) table->item(r, c)->setText("0");
            frame->fitContents();
        }
        resetResult();
    });
    updateOperation();
}
MatrixWindow::InputPanel MatrixWindow::createInput(const QString& title, const QString& prefix)
{
    auto* box = new QGroupBox(title, this);
    box->setObjectName(prefix + "Panel");
    box->setMinimumWidth(270);
    auto* layout = new QVBoxLayout(box);
    auto* dimensions = new QHBoxLayout();
    auto* rows = new QSpinBox(box);
    auto* cols = new QSpinBox(box);
    rows->setObjectName(prefix + "RowsInput");
    cols->setObjectName(prefix + "ColumnsInput");
    rows->setRange(1, 20);
    cols->setRange(1, 20);
    rows->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    cols->setButtonSymbols(QAbstractSpinBox::PlusMinus);
    rows->setFixedWidth(84);
    cols->setFixedWidth(84);
    rows->setValue(2);
    cols->setValue(2);
    dimensions->addWidget(new QLabel(QStringLiteral("行"), box));
    dimensions->addWidget(rows);
    dimensions->addWidget(new QLabel(QStringLiteral("列"), box));
    dimensions->addWidget(cols);
    dimensions->addStretch();
    layout->addLayout(dimensions);
    auto* frame = new MatrixFrame(2, 2, box);
    auto* table = frame->table();
    table->setObjectName(prefix + "Table");
    table->setItemDelegate(new ArrowNavigationDelegate(table));
    {
        const QSignalBlocker blocker(table);
        table->prepareCells();
    }
    frame->fitContents();
    layout->addWidget(frame, 1, Qt::AlignCenter);
    const auto resize = [this, prefix] {
        auto& panel = prefix == "a" ? a_ : b_;
        resizeInput(panel);
        if (prefix == "a" && operation_->currentIndex() == Solve) b_.rows->setValue(a_.rows->value());
    };
    connect(rows, &QSpinBox::valueChanged, this, resize);
    connect(cols, &QSpinBox::valueChanged, this, resize);
    connect(table, &QTableWidget::itemChanged, this, [this] { resetResult(); });
    return {box, frame, table, rows, cols};
}

void MatrixWindow::resizeInput(InputPanel& panel)
{
    const QSignalBlocker blocker(panel.table);
    panel.table->setRowCount(panel.rows->value());
    panel.table->setColumnCount(panel.columns->value());
    panel.table->prepareCells();
    panel.frame->fitContents();
    resetResult();
}

void MatrixWindow::updateOperation()
{
    const int op = operation_->currentIndex();
    const bool usesB = op == Addition || op == Subtraction || op == MatrixProduct || op == Solve;
    b_.box->setVisible(usesB);
    b_.box->setTitle(op == Solve ? QStringLiteral("右端向量 b") : QStringLiteral("矩阵 B"));
    b_.rows->setEnabled(op != Solve);
    b_.columns->setEnabled(op != Solve);
    if (op == Solve) {
        b_.rows->setValue(a_.rows->value());
        b_.columns->setValue(1);
    }
    scalarPanel_->setVisible(op == ScalarProduct);
    hint_->setText(operationHint(op));
    resetResult();
}

void MatrixWindow::resetResult()
{
    if (!resultLabel_) return;
    resultLabel_->setStyleSheet("color: #536078;");
    resultLabel_->setText(QStringLiteral("支持小数和科学计数法；结果可复制。"));
    emptyState_->setText(QStringLiteral("等待计算\n\n在左侧填写矩阵，然后点击“计算”。"));
    emptyState_->setStyleSheet("color: #66758c;");
    emptyState_->show();
    luResult_.reset();
    luFactor_->hide();
    resultFrame_->hide();
    resultText_.clear();
    copyButton_->setEnabled(false);
}

void MatrixWindow::showError(const QString& message)
{
    resetResult();
    resultLabel_->setStyleSheet("color: #b00020;");
    resultLabel_->setText(message);
    emptyState_->setText(QStringLiteral("请检查左侧输入后重新计算。"));
}

Matrix<double> MatrixWindow::readMatrix(InputPanel& panel, const QString& name)
{
    std::vector<double> values;
    values.reserve(static_cast<std::size_t>(panel.table->rowCount() * panel.table->columnCount()));
    for (int r = 0; r < panel.table->rowCount(); ++r) {
        for (int c = 0; c < panel.table->columnCount(); ++c) {
            const auto* cell = panel.table->item(r, c);
            bool valid = false;
            const double value = cell ? cell->text().trimmed().toDouble(&valid) : 0;
            if (!valid || !std::isfinite(value)) {
                panel.table->setCurrentCell(r, c);
                panel.table->setFocus();
                throw std::invalid_argument(QStringLiteral("%1 的第 %2 行、第 %3 列需要填写有限数值。")
                    .arg(name).arg(r + 1).arg(c + 1).toStdString());
            }
            values.push_back(value);
        }
    }
    return Matrix<double>(panel.table->rowCount(), panel.table->columnCount(), values);
}

void MatrixWindow::showMatrix(const Matrix<double>& matrix, const QString& description)
{
    requireFiniteResult(matrix);
    const QSignalBlocker blocker(resultTable_);
    resultTable_->setRowCount(matrix.rows());
    resultTable_->setColumnCount(matrix.columns());
    resultTable_->prepareCells();
    QStringList lines;
    for (int r = 0; r < matrix.rows(); ++r) {
        QStringList entries;
        for (int c = 0; c < matrix.columns(); ++c) {
            const QString text = number(matrix(r, c));
            resultTable_->item(r, c)->setText(text);
            entries.push_back(text);
        }
        lines.push_back(entries.join('\t'));
    }
    resultFrame_->fitContents();
    resultText_ = lines.join('\n');
    resultLabel_->setStyleSheet("color: #146c2e;");
    resultLabel_->setText(description + QStringLiteral("  ·  %1 行 × %2 列").arg(matrix.rows()).arg(matrix.columns()));
    copyButton_->setEnabled(true);
    emptyState_->hide();
    resultFrame_->show();
}

void MatrixWindow::showLUFactor()
{
    if (!luResult_) return;

    switch (luFactor_->currentIndex()) {
    case 0: showMatrix(luResult_->L, QStringLiteral("PA ≈ LU · 单位下三角矩阵 L")); break;
    case 1: showMatrix(luResult_->U, QStringLiteral("PA ≈ LU · 消元结果 U")); break;
    case 2: showMatrix(luResult_->P, QStringLiteral("PA ≈ LU · 行置换矩阵 P")); break;
    }
}

void MatrixWindow::calculate()
{
    // Finish any active cell editor before reading the input tables.
    if (auto* focus = QApplication::focusWidget(); focus && isAncestorOf(focus)) focus->clearFocus();
    resetResult();
    try {
        const auto a = readMatrix(a_, QStringLiteral("矩阵 A"));
        const int op = operation_->currentIndex();
        if (op == Determinant) {
            if (a.rows() != a.columns()) {
                showError(QStringLiteral("行列式需要方阵：A 的行数和列数必须相同。"));
                return;
            }
            const auto determinant = numlab::linalg::determinant(a);
            if (!determinant || !std::isfinite(*determinant)) throw std::overflow_error("nonfinite result");
            resultText_ = number(*determinant);
            resultLabel_->setStyleSheet("color: #146c2e; font-weight: bold;");
            resultLabel_->setText("det(A) = " + resultText_);
            emptyState_->setText(resultText_);
            emptyState_->setStyleSheet("color: #172b4d; font-size: 32px; font-weight: bold;");
            copyButton_->setEnabled(true);
        } else if (op == Transpose) {
            showMatrix(a.Transposition(), QStringLiteral("转置 Aᵀ"));
        } else if (op == ScalarProduct) {
            bool valid = false;
            const double k = scalar_->text().trimmed().toDouble(&valid);
            if (!valid || !std::isfinite(k)) {
                showError(QStringLiteral("标量 k 需要填写有限数值。"));
                return;
            }
            showMatrix(a * k, "A × " + number(k));
        } else if (op == Gaussian) {
            const numlab::linalg::Tolerance tolerance{
                0, 10.0 * std::max(a.rows(), a.columns()) * std::numeric_limits<double>::epsilon()};
            auto reduced = numlab::linalg::gaussian_elimination(a, a.columns(), tolerance);
            const auto rank = std::count_if(reduced.pivotColums.begin(), reduced.pivotColums.end(),
                                           [](int column) { return column >= 0; });
            const Matrix<double> result(a.rows(), a.columns(), reduced.data);
            showMatrix(result, QStringLiteral("行阶梯形 · 数值秩 %1 · 换行 %2 次")
                .arg(static_cast<qlonglong>(rank)).arg(reduced.exchangeCount));
        } else if (op == PivotedLU) {
            luResult_ = numlab::linalg::lu_decompose(a);
            requireFiniteResult(luResult_->L);
            requireFiniteResult(luResult_->U);
            requireFiniteResult(luResult_->P);
            const QSignalBlocker blocker(luFactor_);
            luFactor_->setCurrentIndex(0);
            showLUFactor();
            luFactor_->show();
        } else {
            const auto b = readMatrix(b_, op == Solve ? QStringLiteral("向量 b") : QStringLiteral("矩阵 B"));
            if (op == Addition || op == Subtraction) {
                if (a.rows() != b.rows() || a.columns() != b.columns()) {
                    showError(QStringLiteral("矩阵加减需要 A 与 B 的行数、列数相同。"));
                    return;
                }
                if (op == Addition) showMatrix(a + b, "A + B");
                else showMatrix(a - b, "A − B");
            } else if (op == MatrixProduct) {
                if (a.columns() != b.rows()) {
                    showError(QStringLiteral("矩阵乘法需要 A 的列数（%1）等于 B 的行数（%2）。")
                        .arg(a.columns()).arg(b.rows()));
                    return;
                }
                showMatrix(a * b, "A × B");
            } else if (op == Solve) {
                const auto x = numlab::linalg::solve(a, b);
                double residual = 0;
                const auto reconstructed = a * x;
                for (int i = 0; i < b.rows(); ++i) {
                    const double difference = std::abs(reconstructed(i, 0) - b(i, 0));
                    if (!std::isfinite(difference)) throw std::overflow_error("nonfinite result");
                    residual = std::max(residual, difference);
                }
                showMatrix(x, QStringLiteral("解向量 x · 最大残差 %1").arg(number(residual)));
            }
        }
    } catch (const std::overflow_error&) {
        showError(QStringLiteral("计算结果超出有限数值范围，请减小输入数值或调整尺度。"));
    } catch (const std::exception& error) {
        const QString message = QString::fromUtf8(error.what());
        if (message == "no answer") showError(QStringLiteral("方程组无解：存在互相矛盾的方程。"));
        else if (message == "infinite solutions") showError(QStringLiteral("方程组在当前容差下有无穷多解，不能返回唯一解。"));
        else showError(message);
    }
}

void MatrixWindow::fillInput(InputPanel& panel, int rows, int cols, const std::vector<double>& values)
{
    {
        const QSignalBlocker blockRows(panel.rows), blockCols(panel.columns);
        panel.rows->setValue(rows);
        panel.columns->setValue(cols);
    }
    resizeInput(panel);
    const QSignalBlocker blocker(panel.table);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            panel.table->item(r, c)->setText(number(values[static_cast<std::size_t>(r * cols + c)]));
    panel.frame->fitContents();
}

void MatrixWindow::loadExample()
{
    const int op = operation_->currentIndex();
    if (op == MatrixProduct) {
        fillInput(a_, 2, 3, {1, 2, 3, 4, 5, 6});
        fillInput(b_, 3, 2, {7, 8, 9, 10, 11, 12});
    } else if (op == Solve) {
        fillInput(a_, 2, 2, {2, 1, 1, 3});
        fillInput(b_, 2, 1, {5, 7});
    } else if (op == Transpose) {
        fillInput(a_, 2, 3, {1, 2, 3, 4, 5, 6});
    } else if (op == Gaussian || op == PivotedLU) {
        fillInput(a_, 3, 3, {0, 2, 1, 1, 0, 3, 4, 5, 6});
    } else {
        fillInput(a_, 2, 2, {2, 1, 1, 3});
        if (op == Addition || op == Subtraction) fillInput(b_, 2, 2, {1, 2, 3, 4});
        if (op == ScalarProduct) scalar_->setText("2");
    }
    updateOperation();
}
