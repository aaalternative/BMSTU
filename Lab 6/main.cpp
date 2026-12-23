#include <iostream>
#include <utility>
#include <string>

using namespace std;

// ============================================================================
// Вспомогательный класс для демонстрации (Точка на плоскости)
// ============================================================================
class MyPoint {
    int x, y;
public:
    MyPoint(int x, int y) : x(x), y(y) {
        cout << "  [MyPoint] Конструктор: (" << x << ", " << y << ")" << endl;
    }

    ~MyPoint() {
        cout << "  [MyPoint] Деструктор: (" << x << ", " << y << ")" << endl;
    }

    void Print() const {
        cout << "  Точка MyPoint(" << x << ", " << y << ")" << endl;
    }

    void Move(int dx, int dy) {
        x += dx;
        y += dy;
    }
};

// ============================================================================
// Часть 1: Шаблон умного указателя MyUnique (аналог std::unique_ptr)
// ============================================================================
template<class T>
class MyUnique {
    T* p = nullptr;

public:
    // Конструктор, принимающий «сырой» указатель
    explicit MyUnique(T* ptr = nullptr) : p(ptr) {}

    // Деструктор
    ~MyUnique() {
        delete p;
    }

    // Запрет копирования
    MyUnique(const MyUnique&) = delete;
    MyUnique& operator=(const MyUnique&) = delete;

    // Конструктор перемещения
    MyUnique(MyUnique&& other) noexcept : p(other.p) {
        other.p = nullptr;
    }

    // Оператор присваивания с перемещением
    MyUnique& operator=(MyUnique&& other) noexcept {
        if (this != &other) {
            delete p;
            p = other.p;
            other.p = nullptr;
        }
        return *this;
    }

    // Получение «сырого» указателя
    T* get() const {
        return p;
    }

    // Перегрузка оператора разыменования *
    T& operator*() const {
        return *p;
    }

    // Перегрузка оператора доступа к членам ->
    T* operator->() const {
        return p;
    }
};

// Глобальная шаблонная функция создания MyUnique (с идеальной передачей)
template<typename T, typename... Args>
MyUnique<T> Make_MyUnique(Args&&... args) {
    return MyUnique<T>(new T(forward<Args>(args)...));
}

// ============================================================================
// Часть 2: Шаблон умного указателя MyShared (аналог std::shared_ptr)
// ============================================================================
template<class T>
class MyShared {
    T* p = nullptr;
    size_t* count = nullptr;

    // Вспомогательный метод для уменьшения счетчика и освобождения памяти
    void release() {
        if (count) {
            (*count)--;
            if (*count == 0) {
                delete p;
                delete count;
            }
        }
        p = nullptr;
        count = nullptr;
    }

public:
    // Конструктор, принимающий «сырой» указатель
    explicit MyShared(T* ptr = nullptr) : p(ptr) {
        if (p) {
            count = new size_t(1);
        }
    }

    // Деструктор
    ~MyShared() {
        release();
    }

    // Конструктор копирования
    MyShared(const MyShared& other) : p(other.p), count(other.count) {
        if (count) {
            (*count)++;
        }
    }

    // Оператор присваивания с копированием
    MyShared& operator=(const MyShared& other) {
        if (this != &other) {
            release();
            p = other.p;
            count = other.count;
            if (count) {
                (*count)++;
            }
        }
        return *this;
    }

    // Конструктор перемещения
    MyShared(MyShared&& other) noexcept : p(other.p), count(other.count) {
        other.p = nullptr;
        other.count = nullptr;
    }

    // Оператор присваивания с перемещением
    MyShared& operator=(MyShared&& other) noexcept {
        if (this != &other) {
            release();
            p = other.p;
            count = other.count;
            other.p = nullptr;
            other.count = nullptr;
        }
        return *this;
    }

    // Получение «сырого» указателя
    T* get() const {
        return p;
    }

    // Получение текущего значения счетчика ссылок
    size_t use_count() const {
        return count ? *count : 0;
    }

    // Перегрузка оператора разыменования *
    T& operator*() const {
        return *p;
    }

    // Перегрузка оператора доступа к членам ->
    T* operator->() const {
        return p;
    }
};

// Глобальная шаблонная функция создания MyShared (с идеальной передачей)
template<typename T, typename... Args>
MyShared<T> Make_MyShared(Args&&... args) {
    return MyShared<T>(new T(forward<Args>(args)...));
}

// ============================================================================
// Демонстрация работы в функции main
// ============================================================================
int main() {
    setlocale(LC_ALL, "Russian");

    cout << "=== ЧАСТЬ 1: Демонстрация MyUnique ===" << endl;
    {
        // Создание с помощью Make_MyUnique
        auto u1 = Make_MyUnique<MyPoint>(10, 20);
        u1->Print();              // Использование оператора ->
        (*u1).Move(5, -5);        // Использование оператора *
        u1->Print();
        cout << "  Адрес u1 (get): " << u1.get() << endl;

        // Копирование запрещено (следующие строки вызовут ошибку компиляции):
        // MyUnique<MyPoint> u_copy = u1;
        // MyUnique<MyPoint> u_assign; u_assign = u1;

        // Перемещение владения (конструктор перемещения)
        MyUnique<MyPoint> u2 = move(u1);
        cout << "  После перемещения u1 -> u2:" << endl;
        cout << "  Адрес u1: " << u1.get() << ", адрес u2: " << u2.get() << endl;
        u2->Print();

        // Присваивание с перемещением
        auto u3 = Make_MyUnique<MyPoint>(100, 200);
        cout << "  Присваивание u3 = move(u2):" << endl;
        u3 = move(u2); // Старый объект u3 (100, 200) будет сразу удален
        u3->Print();
    } // Здесь u3 выходит из области видимости, вызывается деструктор MyPoint(15, 15)

    cout << "\n=== ЧАСТЬ 2: Демонстрация MyShared ===" << endl;
    {
        // Создание с помощью Make_MyShared
        auto s1 = Make_MyShared<MyPoint>(1, 2);
        cout << "  s1 создан. Счетчик ссылок: " << s1.use_count() << endl;
        s1->Print();

        {
            // Копирование указателя (конструктор копирования)
            MyShared<MyPoint> s2 = s1;
            cout << "  s2 скопирован из s1. Счетчик: " << s1.use_count() << endl;

            // Присваивание с копированием
            MyShared<MyPoint> s3;
            s3 = s2;
            cout << "  s3 получил копию s2. Счетчик: " << s3.use_count() << endl;

            (*s3).Move(10, 10);
            s1->Print(); // Изменения видны через любой указатель
        } // s2 и s3 уничтожаются, но объект MyPoint жив

        cout << "  После выхода s2 и s3 из области видимости. Счетчик s1: " << s1.use_count() << endl;

        // Перемещение MyShared
        MyShared<MyPoint> s4 = move(s1);
        cout << "  После перемещения s1 -> s4:" << endl;
        cout << "  Адрес s1: " << s1.get() << " (счетчик: " << s1.use_count() << ")" << endl;
        cout << "  Адрес s4: " << s4.get() << " (счетчик: " << s4.use_count() << ")" << endl;
        s4->Print();
    } // s4 выходит из области видимости, счетчик становится 0, объект удаляется

    cout << "\nПрограмма успешно завершена." << endl;
    return 0;
}