#pragma once

#include "numlab/core/matrix.h"

#include <QString>
#include <QWidget>

#include <vector>

class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class MatrixTableWidget;

class MatrixWindow final : public QWidget {
public:
    explicit MatrixWindow(QWidget* parent = nullptr);

private:
    struct InputPanel {
        QGroupBox* box;
        MatrixTableWidget* table;
        QSpinBox* rows;
        QSpinBox* columns;
    };

    InputPanel createInput(const QString& title, const QString& prefix);
    void updateOperation();
    void resizeInput(InputPanel& panel);
    void resetResult();
    void showError(const QString& message);
    void showMatrix(const numlab::Matrix<double>& matrix, const QString& description);
    numlab::Matrix<double> readMatrix(InputPanel& panel, const QString& name);
    void calculate();
    void loadExample();
    void fillInput(InputPanel& panel, int rows, int cols, const std::vector<double>& values);

    InputPanel a_{};
    InputPanel b_{};
    QComboBox* operation_{};
    QLabel* hint_{};
    QWidget* scalarPanel_{};
    QLineEdit* scalar_{};
    QLabel* resultLabel_{};
    MatrixTableWidget* resultTable_{};
    QPushButton* copyButton_{};
    QString resultText_;
};
