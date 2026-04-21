#include <iostream>
#include <cstdlib>
#include <Windows.h>
#include <ctime>

using namespace std;

class SparseMatrix
{
private:
    class Node
    {
    public:
        int row;
        int column;
        int value;
        Node* next;

        Node(int r, int c, int v)
        {
            row = r;
            column = c;
            value = v;
            next = nullptr;
        }
    };

    int rows;
    int columns;
    Node* head;

    void Clear() {
        while (head != nullptr)
        {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
    }

    void CleanZeros() {
        Node* current = head;
        Node* prev = nullptr;
        while (current != nullptr) {
            if (current->value == 0) {
                if (prev == nullptr) {
                    head = current->next;
                }
                else {
                    prev->next = current->next;
                }
                Node* temp = current;
                current = current->next;
                delete temp;
            }
            else {
                prev = current;
                current = current->next;
            }
        }
    }

public:
    SparseMatrix()
    {
        rows = 0;
        columns = 0;
        head = nullptr;
    }

    SparseMatrix(int r, int c)
    {
        if (r <= 0 || c <= 0)
        {
            abort();
        }
        rows = r;
        columns = c;
        head = nullptr;
    }

    SparseMatrix(const int* arr, int r, int c)
    {
        if (arr == nullptr || r <= 0 || c <= 0)
        {
            abort();
        }
        rows = r;
        columns = c;
        head = nullptr;

        for (int i = 0; i < r; i++)
        {
            for (int j = 0; j < c; j++)
            {
                int value = arr[i * c + j];
                if (value != 0)
                {
                    Node* newNode = new Node(i, j, value);
                    newNode->next = head;
                    head = newNode;
                }
            }
        }
    }

    SparseMatrix(const SparseMatrix& other) {
        rows = other.rows;
        columns = other.columns;
        head = nullptr;

        if (other.head == nullptr)
            return;

        head = new Node(other.head->row, other.head->column, other.head->value);
        Node* tail = head;
        Node* otherCurrent = other.head->next;

        while (otherCurrent != nullptr)
        {
            tail->next = new Node(otherCurrent->row, otherCurrent->column, otherCurrent->value);
            tail = tail->next;
            otherCurrent = otherCurrent->next;
        }
    }

    SparseMatrix(SparseMatrix&& other) noexcept
    {
        rows = other.rows;
        columns = other.columns;
        head = other.head;

        other.rows = 0;
        other.columns = 0;
        other.head = nullptr;
    }

    ~SparseMatrix() {
        Clear();
    }

    int getRows() const { return rows; }
    int getCols() const { return columns; }

    SparseMatrix& operator=(const SparseMatrix& other) {
        if (this == &other)
            return *this;

        SparseMatrix temp(other);
        swap(rows, temp.rows);
        swap(columns, temp.columns);
        swap(head, temp.head);

        return *this;
    }

    SparseMatrix& operator=(SparseMatrix&& other) noexcept
    {
        if (this == &other)
            return *this;

        Clear();

        rows = other.rows;
        columns = other.columns;
        head = other.head;
        other.rows = 0;
        other.columns = 0;
        other.head = nullptr;

        return *this;
    }

    int operator()(int r, int c) const {
        if (r < 0 || r >= rows || c < 0 || c >= columns) abort();
        Node* curr = head;
        while (curr != nullptr) {
            if (curr->row == r && curr->column == c)
                return curr->value;
            curr = curr->next;
        }
        return 0;
    }

    int& operator()(int r, int c) {
        if (r < 0 || r >= rows || c < 0 || c >= columns)
            abort();

        Node* curr = head;
        while (curr != nullptr) {
            if (curr->row == r && curr->column == c)
                return curr->value;
            curr = curr->next;
        }

        Node* newNode = new Node(r, c, 0); 
        newNode->next = head;
        head = newNode;

        return head->value;
    }

    explicit operator int* () const {
        if (rows == 0 || columns == 0) 
            return nullptr;

        int* arr = new int[rows * columns]();
        Node* curr = head;

        while (curr != nullptr) {
            arr[curr->row * columns + curr->column] = curr->value;
            curr = curr->next;
        }
        return arr;
    }

    bool operator==(const SparseMatrix& other) const {
        if (rows != other.rows || columns != other.columns)
            return false;

        for (int i = 0; i < rows; i++)
        {
            for (int j = 0; j < columns; j++)
            {
                if ((*this)(i, j) != other(i, j))
                    return false;
            }
        }

        return true;
    }

    bool operator!=(const SparseMatrix& other) const {
        return !(*this == other);
    }

    SparseMatrix operator+(const SparseMatrix& other) const {
        if (rows != other.rows || columns != other.columns) {
            cout << "\n\nСума матриць: Неможливо додати, бо розміри не збігаються ("
                << rows << "x" << columns << " та "
                << other.rows << "x" << other.columns << ")" << endl;
            return SparseMatrix();
        }

        SparseMatrix result(rows, columns);
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < columns; j++) {
                result(i, j) = (*this)(i, j) + other(i, j);
            }
        }
        result.Optimize();
        return result;
    }

    SparseMatrix operator*(const int scalar) const {
        SparseMatrix result(rows, columns);

        if (scalar == 0)
            return result;

        Node* current = head;

        while (current != nullptr) {
            result(current->row, current->column) = current->value * scalar;
            current = current->next;
        }
        result.Optimize();
        return result;
    }

    SparseMatrix operator*(const SparseMatrix& other) const {
        if (columns != other.rows) {
            cout << "\n\nДобуток матриць: Неможливо помножити, кількість стовпців М1 ("
                << columns << ") не дорівнює кількості рядків М2 ("
                << other.rows << ")!" << endl;
            return SparseMatrix();
        }

        SparseMatrix result(rows, other.columns);
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < other.columns; j++) {
                int sum = 0;
                for (int k = 0; k < columns; k++) {
                    sum += (*this)(i, k) * other(k, j);
                }
                result(i, j) = sum;
            }
        }
        result.Optimize();
        return result;
    }

    SparseMatrix operator!() const {
        SparseMatrix result(columns, rows);
        Node* current = head;
        while (current != nullptr) {
            result(current->column, current->row) = current->value;
            current = current->next;
        }
        result.Optimize();
        return result;
    }

    friend ostream& operator<<(ostream& os, const SparseMatrix& matrix);
    friend istream& operator>>(istream& is, SparseMatrix& matrix);

    void Optimize() {
        CleanZeros();
    }
};

ostream& operator<<(ostream& os, const SparseMatrix& matrix) {
    if (matrix.rows == 0 || matrix.columns == 0) {
        os << "Порожня матриця" << endl;
        return os;
    }

    for (int i = 0; i < matrix.rows; i++)
    {
        for (int j = 0; j < matrix.columns; j++)
        {
            os << matrix(i, j) << "\t";
        }
        os << endl;
    }
    return os;
}

istream& operator>>(istream& is, SparseMatrix& matrix) {
    int r, c;
    is >> r >> c;
    if (r <= 0 || c <= 0) {
        abort();
    }
    matrix = SparseMatrix(r, c);

    for (int i = 0; i < r; i++)
    {
        for (int j = 0; j < c; j++)
        {
            int value;
            is >> value;
            matrix(i, j) = value;
        }
    }
    matrix.Optimize();
    return is;
}


int main()
{
	SetConsoleCP(1251);
	SetConsoleOutputCP(1251);

    srand(time(0));

    int randRows = rand() % 10 + 1;
    int randCols = rand() % 10 + 1;
    SparseMatrix matrix1(randRows, randCols);

    int elementsCount = (randRows * randCols) / 3;
    if (elementsCount == 0) elementsCount = 1; 

    for (int i = 0; i < elementsCount; i++) {
        int rRow = rand() % randRows;
        int rCol = rand() % randCols;
        int rVal = rand() % 99 + 1;

        matrix1(rRow, rCol) = rVal;
    }

    cout << "Згенеровано матрицю розміром " << randRows << "x" << randCols << ":\n";
    cout << matrix1 << endl;

    cout << "\n\nВведіть розміри (рядки та стовпці), а потім одразу всі елементи Матриці 2:\n";
    cout << "Наприклад: 2 2\n1 2\n3 4\n";
    SparseMatrix matrix2;
    cin >> matrix2;
    cout << "\n\nМатриця 2:" << endl;
    cout << matrix2;

    SparseMatrix sum = matrix1 + matrix2;
    cout << "\n\nСума матриць:" << endl;
    cout << sum;

    SparseMatrix product = matrix1 * matrix2;
    cout << "\n\nДобуток матриць:" << endl;
	cout << product;

	SparseMatrix transposed = !matrix1;
	cout << "\n\nТранспонована матриця 1:"  << endl;
    cout <<transposed;

    cout << "\n\nПеретворення m1 до одновимірного масиву (operator int*): \n";
    int* flatArray = (int*)matrix1;
    for (int i = 0; i < matrix1.getRows() * matrix1.getCols(); i++) {
        cout << flatArray[i] << " ";
    }
    cout << "\n\n";
    delete[] flatArray;

    cout << "Чи рівні m1 та m2? " << (matrix1 == matrix2 ? "Так" : "Ні") << "\n";
    cout << "Чи нерівні m1 та m2? " << (matrix1 != matrix2 ? "Так" : "Ні") << "\n\n";
}