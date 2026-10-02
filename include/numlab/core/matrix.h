#pragma once

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>
#include <utility>

namespace numlab {

    template<typename T> class Matrix {
    private:
        int row{};
        int col{};
        std::vector<T> matrix{};

    public:
        using value_type = T;

        Matrix(int r, int c, std::vector<T>& data);

        Matrix(int r, int c);

        Matrix(const Matrix& other);

        Matrix(Matrix&& other);

        Matrix& operator=(const Matrix& other);

        Matrix& operator=(Matrix&& other);

        Matrix operator+(const Matrix& other) const;

        Matrix operator-(const Matrix& other) const;

        Matrix operator*(const T k) const;

        Matrix operator*(const Matrix& other) const;

        Matrix Transposition() const;

        int rows() const noexcept { return row; }

        int columns() const noexcept { return col; }

        const std::vector<T>& data() const noexcept { return matrix; }

        T& operator()(int r, int c);

        const T& operator()(int r, int c) const;

    };

    template<typename T>
    Matrix<T>::Matrix(int r, int c, std::vector<T>& data)
    {
        if (r < 0 || c < 0) {
            throw std::invalid_argument("Matrix dimensions cannot be negative");
        }
        const auto rows = static_cast<std::size_t>(r);
        const auto cols = static_cast<std::size_t>(c);
        const auto maxCount = static_cast<std::size_t>(std::numeric_limits<int>::max());

        if (cols != 0 && rows > maxCount / cols) {
            throw std::invalid_argument("Matrix dimensions are too large");
        }
        if (rows * cols != data.size()) {
            throw std::invalid_argument("Matrix data size does not match dimensions");
        }
        row = r;
        col = c;
        matrix = data;
    }

    template<typename T>
    Matrix<T>::Matrix(int r, int c)
    {
        if (r < 0 || c < 0) {
            throw std::invalid_argument("Matrix dimensions cannot be negative");
        }
        const auto rows = static_cast<std::size_t>(r);
        const auto cols = static_cast<std::size_t>(c);
        const auto maxCount = static_cast<std::size_t>(std::numeric_limits<int>::max());

        if (cols != 0 && rows > maxCount / cols) {
            throw std::invalid_argument("Matrix dimensions are too large");
        }

        row = r;
        col = c;

        if (!(r && c)) {
            return;
        }
        matrix = std::vector<T>(row * col);
    }
    //拷贝构造
    template<typename T>
    Matrix<T>::Matrix(const Matrix& other)
    {
        matrix = other.data();
        row = other.rows();
        col = other.columns();
    }
    //移动构造
    template<typename T>
    Matrix<T>::Matrix(Matrix&& other)
    {
        matrix = std::move(other.matrix);
        row = other.rows();
        col = other.columns();

        other.row = 0;
        other.col = 0;
    }
    //拷贝赋值
    template<typename T>
    Matrix<T>& Matrix<T>::operator=(const Matrix& other)
    {
        matrix = other.data();
        row = other.rows();
        col = other.columns();

        return *this;
    }
    //移动赋值
    template<typename T>
    Matrix<T>& Matrix<T>::operator=(Matrix&& other)
    {
        if (this == &other) {
            return *this;
        }
        matrix = std::move(other.matrix);
        row = other.rows();
        col = other.columns();

        other.row = 0;
        other.col = 0;

        return *this;
    }

    template<typename T>
    Matrix<T> Matrix<T>::operator+(const Matrix& other) const
    {
        if (row != other.rows() || col != other.columns()) {
            throw std::invalid_argument("size mismatch");
        }
        Matrix newMatrix = Matrix(row, col);
        for (std::size_t i = 0;i < newMatrix.data().size();i++) {
            newMatrix.matrix[i] = this->data()[i] + other.data()[i];
        }
        return newMatrix;
    }

    template<typename T>
    Matrix<T> Matrix<T>::operator-(const Matrix& other) const
    {
        if (row != other.rows() || col != other.columns()) {
            throw std::invalid_argument("size mismatch");
        }
        Matrix newMatrix = Matrix(row, col);
        for (std::size_t i = 0;i < newMatrix.data().size();i++) {
            newMatrix.matrix[i] = this->data()[i] - other.data()[i];
        }
        return newMatrix;
    }

    template<typename T>
    Matrix<T> Matrix<T>::operator*(T k) const
    {
        Matrix newMatrix = Matrix(row, col);
        for (std::size_t i = 0;i < newMatrix.data().size();i++) {
            newMatrix.matrix[i] = this->data()[i] * k;
        }
        return newMatrix;
    }

    template<typename T>
    Matrix<T> operator*(typename Matrix<T>::value_type k, const Matrix<T>& matrix)
    {
        return matrix * k;
    }

    template<typename T>
    Matrix<T> Matrix<T>::operator*(const Matrix<T>& other) const
    {
        if (this->columns() != other.rows()) {
            throw std::invalid_argument("size mismatch");
        }
        Matrix newMatrix = Matrix(row, other.columns());
        for (int i = 0;i < row;i++) {
            for (int j = 0;j < other.columns();j++) {
                for (int k = 0;k < col;k++) {
                    newMatrix(i, j) += (*this)(i, k) * other(k, j);
                }
            }
        }
        return newMatrix;
    }

    template<typename T>
    Matrix<T> Matrix<T>::Transposition() const
    {
        std::vector<T> transposed(matrix.size());

        for (int r = 0; r < row; ++r) {
            for (int c = 0; c < col; ++c) {
                transposed[c * row + r] = matrix[r * col + c];
            }
        }

        return Matrix(col, row, transposed);
    }
    //写入
    template<typename T>
    T& Matrix<T>::operator()(int r, int c)
    {
        if (r < 0 || r >= row || c < 0 || c >= col) {
            throw std::out_of_range("Matrix index out of range");
        }
        return matrix[r * col + c];
    }
    //读取
    template<typename T>
    const T& Matrix<T>::operator()(int r, int c) const
    {
        if (r < 0 || r >= row || c < 0 || c >= col) {
            throw std::out_of_range("Matrix index out of range");
        }
        return matrix[r * col + c];
    }

                                                                                                                        
}  // namespace numlab
