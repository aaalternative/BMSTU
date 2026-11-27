#include <algorithm>
#include <clocale>
#include <deque>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <stdexcept>
#include <string>
#include <utility>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

/**
 * Класс Book (Книга) — вариант 14.
 * Поля:
 *  - author    : ФИО автора
 *  - title     : название книги
 *  - publisher : издательство
 *  - year      : год издания
 *  - pages     : число страниц
 *
 * ОБОСНОВАНИЕ ОТСУТСТВИЯ ПОЛЬЗОВАТЕЛЬСКИХ КОНСТРУКТОРОВ КОПИРОВАНИЯ/ПЕРЕМЕЩЕНИЯ
 * И ОПЕРАТОРОВ ПРИСВАИВАНИЯ (ПРАВИЛО НУЛЯ / RULE OF ZERO):
 * 1. Класс Book не содержит «сырых» указателей (raw pointers), не выделяет
 *    динамическую память вручную (new/delete) и не владеет внешними ресурсами
 *    (файловыми дескрипторами, сокетами и т.д.).
 * 2. Строковые поля представлены стандартным типом std::string (реализующим
 *    идиому RAII с корректным глубоким копированием и эффективным noexcept-перемещением),
 *    а числовые поля имеют тривиальный тип int.
 * 3. Сгенерированные компилятором конструктор копирования, конструктор перемещения,
 *    операторы присваивания с копированием и перемещением, а также деструктор
 *    (= default) полностью безопасны, исключают утечки памяти и обеспечивают
 *    оптимальную производительность при работе с std::deque, std::list,
 *    std::copy и std::sort.
 */
class Book {
private:
    std::string author;     // ФИО автора
    std::string title;      // Название
    std::string publisher;  // Издательство
    int year;               // Год издания
    int pages;              // Число страниц

public:
    // 1. Конструктор по умолчанию
    Book()
        : author("Не указан"),
          title("Без названия"),
          publisher("Не указано"),
          year(0),
          pages(0) {}

    // 2. Конструктор с параметрами
    Book(std::string author,
         std::string title,
         std::string publisher,
         int year,
         int pages)
        : author(std::move(author)),
          title(std::move(title)),
          publisher(std::move(publisher)),
          year(year),
          pages(pages) {
        if (year < 0 || pages < 0) {
            throw std::invalid_argument("Год издания и число страниц не могут быть отрицательными.");
        }
    }

    // 3. Специальные функции-члены оставлены по умолчанию (Правило нуля)
    Book(const Book& other) = default;
    Book(Book&& other) noexcept = default;
    Book& operator=(const Book& other) = default;
    Book& operator=(Book&& other) noexcept = default;
    ~Book() = default;

    // Геттеры
    const std::string& getAuthor() const { return author; }
    const std::string& getTitle() const { return title; }
    const std::string& getPublisher() const { return publisher; }
    int getYear() const { return year; }
    int getPages() const { return pages; }

    // Сеттеры
    void setAuthor(const std::string& newAuthor) { author = newAuthor; }
    void setTitle(const std::string& newTitle) { title = newTitle; }
    void setPublisher(const std::string& newPublisher) { publisher = newPublisher; }

    void setYear(int newYear) {
        if (newYear < 0) {
            throw std::invalid_argument("Год издания не может быть отрицательным.");
        }
        year = newYear;
    }

    void setPages(int newPages) {
        if (newPages < 0) {
            throw std::invalid_argument("Число страниц не может быть отрицательным.");
        }
        pages = newPages;
    }

    /**
     * Перегруженный оператор '<' для сортировки по ФИО автора.
     * Используется алгоритмом std::sort(begin, end) с двумя параметрами.
     * При совпадении ФИО автора выполняется дополнительное сравнение по названию
     * для обеспечения строгого слабого порядка (strict weak ordering).
     */
    bool operator<(const Book& other) const {
        if (author != other.author) {
            return author < other.author;
        }
        return title < other.title;
    }

    // Перегруженный оператор равенства
    bool operator==(const Book& other) const {
        return author == other.author &&
               title == other.title &&
               publisher == other.publisher &&
               year == other.year &&
               pages == other.pages;
    }

    // Перегруженная операция вставки в поток вывода
    friend std::ostream& operator<<(std::ostream& os, const Book& book);

    // Перегруженная операция извлечения из потока ввода
    friend std::istream& operator>>(std::istream& is, Book& book);
};

std::ostream& operator<<(std::ostream& os, const Book& book) {
    os << "Автор: " << book.author
       << " | Название: \"" << book.title << "\""
       << " | Издательство: " << book.publisher
       << " | Год: " << book.year
       << " | Страниц: " << book.pages;
    return os;
}

std::istream& operator>>(std::istream& is, Book& book) {
    std::string author;
    std::string title;
    std::string publisher;
    int year = 0;
    int pages = 0;

    // Пропускаем начальные пробелы и пустые строки перед чтением ФИО автора
    if (!std::getline(is >> std::ws, author)) {
        return is;
    }
    if (!std::getline(is, title)) {
        return is;
    }
    if (!std::getline(is, publisher)) {
        return is;
    }
    if (!(is >> year >> pages)) {
        return is;
    }

    // Очищаем остаток строки после считывания числовых полей
    is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (year < 0 || pages < 0) {
        is.setstate(std::ios::failbit);
        return is;
    }

    book.author = std::move(author);
    book.title = std::move(title);
    book.publisher = std::move(publisher);
    book.year = year;
    book.pages = pages;

    return is;
}

// Перегруженная операция вставки в поток << для контейнера std::deque<Book>
std::ostream& operator<<(std::ostream& os, const std::deque<Book>& books) {
    if (books.empty()) {
        os << "  [Контейнер std::deque<Book> пуст]\n";
        return os;
    }
    std::size_t index = 1;
    for (const auto& book : books) {
        os << "  " << index++ << ". " << book << '\n';
    }
    return os;
}

// Перегруженная операция вставки в поток << для контейнера std::list<Book>
std::ostream& operator<<(std::ostream& os, const std::list<Book>& books) {
    if (books.empty()) {
        os << "  [Контейнер std::list<Book> пуст]\n";
        return os;
    }
    std::size_t index = 1;
    for (const auto& book : books) {
        os << "  " << index++ << ". " << book << '\n';
    }
    return os;
}

/**
 * Создает демонстрационный файл input.txt, если он отсутствует в рабочей директории.
 */
void createSampleInputFileIfMissing(const std::string& filename) {
    std::ifstream checkFile(filename);
    if (checkFile.is_open()) {
        return;
    }

    std::ofstream sampleOut(filename);
    if (!sampleOut.is_open()) {
        throw std::runtime_error("Не удалось создать файл " + filename);
    }

    sampleOut << "Пушкин Александр Сергеевич\n"
              << "Капитанская дочка\n"
              << "Эксмо\n"
              << "2020 320\n"
              << "Достоевский Фёдор Михайлович\n"
              << "Преступление и наказание\n"
              << "АСТ\n"
              << "2019 672\n"
              << "Булгаков Михаил Афанасьевич\n"
              << "Мастер и Маргарита\n"
              << "Азбука\n"
              << "2021 480\n"
              << "Толстой Лев Николаевич\n"
              << "Война и мир. Том 1\n"
              << "Наука\n"
              << "2018 544\n"
              << "Чехов Антон Павлович\n"
              << "Вишнёвый сад\n"
              << "Детская литература\n"
              << "2017 256\n"
              << "Лермонтов Михаил Юрьевич\n"
              << "Герой нашего времени\n"
              << "Просвещение\n"
              << "2022 288\n";

    std::cout << "[Инфо] Файл \"" << filename
              << "\" не найден, поэтому создан демонстрационный файл с исходными данными.\n";
}

/**
 * Демонстрация всех возможностей класса Book:
 * конструкторов, копирования, перемещения, присваивания, геттеров/сеттеров и операторов.
 */
void demonstrateClassFeatures() {
    std::cout << "=== Демонстрация возможностей класса Book ===\n";

    // 1. Конструктор по умолчанию и сеттеры
    Book defaultBook;
    defaultBook.setAuthor("Гоголь Николай Васильевич");
    defaultBook.setTitle("Мёртвые души");
    defaultBook.setPublisher("Эксмо");
    defaultBook.setYear(2020);
    defaultBook.setPages(352);
    std::cout << "1. Конструктор по умолчанию + сеттеры:\n   " << defaultBook << '\n';

    // 2. Конструктор с параметрами
    Book paramBook("Тургенев Иван Сергеевич", "Отцы и дети", "АСТ", 2021, 320);
    std::cout << "2. Конструктор с параметрами:\n   " << paramBook << '\n';

    // 3. Конструктор копирования
    Book copiedBook(paramBook);
    std::cout << "3. Конструктор копирования:\n   " << copiedBook << '\n';

    // 4. Оператор присваивания с копированием
    Book assignedBook;
    assignedBook = defaultBook;
    std::cout << "4. Присваивание с копированием:\n   " << assignedBook << '\n';

    // 5. Конструктор перемещения и присваивание с перемещением
    Book movedBook(std::move(copiedBook));
    Book moveAssignedBook;
    moveAssignedBook = std::move(assignedBook);
    std::cout << "5. Конструктор перемещения:\n   " << movedBook << '\n';
    std::cout << "6. Присваивание с перемещением:\n   " << moveAssignedBook << "\n\n";
}

int main() {
    std::setlocale(LC_ALL, "");
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    const std::string inputFilename = "input.txt";
    const std::string outputFilename = "output.txt";

    try {
        // Демонстрация конструкторов, копирования, перемещения и операторов класса Book
        demonstrateClassFeatures();

        // Создание входного файла, если он отсутствует
        createSampleInputFileIfMissing(inputFilename);

        // 1. Чтение исходных данных из input.txt в контейнер std::deque<Book>
        std::ifstream fin(inputFilename);
        if (!fin.is_open()) {
            throw std::runtime_error("Ошибка открытия входного файла: " + inputFilename);
        }

        std::deque<Book> sourceDeque;
        Book tempBook;
        while (fin >> tempBook) {
            sourceDeque.push_back(std::move(tempBook));
        }
        fin.close();

        if (sourceDeque.empty()) {
            throw std::runtime_error("Файл " + inputFilename + " пуст или содержит некорректные данные.");
        }

        // 2. Копирование исходного контейнера std::deque<Book> в std::list<Book>
        //    с помощью алгоритма std::copy
        std::list<Book> targetList;
        std::copy(sourceDeque.begin(), sourceDeque.end(), std::back_inserter(targetList));

        // 3. Открытие выходного файла output.txt и запись исходного контейнера
        //    с использованием перегруженной операции вставки в поток <<
        std::ofstream fout(outputFilename);
        if (!fout.is_open()) {
            throw std::runtime_error("Ошибка открытия выходного файла: " + outputFilename);
        }

        fout << "====================================================================\n";
        fout << "1. ИСХОДНЫЙ КОНТЕЙНЕР std::deque<Book> (ДО СОРТИРОВКИ):\n";
        fout << "====================================================================\n";
        fout << sourceDeque << '\n';

        // 4. Сортировка объектов в исходном контейнере std::deque<Book> по ФИО автора
        //    с помощью std::sort с двумя параметрами: begin() и end()
        std::sort(sourceDeque.begin(), sourceDeque.end());

        fout << "====================================================================\n";
        fout << "2. КОНТЕЙНЕР std::deque<Book> ПОСЛЕ СОРТИРОВКИ (ПО ФИО АВТОРА):\n";
        fout << "====================================================================\n";
        fout << sourceDeque << '\n';

        fout << "====================================================================\n";
        fout << "3. ЦЕЛЕВОЙ КОНТЕЙНЕР std::list<Book> (СКОПИРОВАН ЧЕРЕЗ std::copy):\n";
        fout << "====================================================================\n";
        fout << targetList;

        fout.close();

        // Вывод в консоль для проверки
        std::cout << "=== Данные успешно обработаны и записаны в \"" << outputFilename << "\" ===\n\n";
        std::cout << "1. Контейнер std::deque<Book> после сортировки (по ФИО автора):\n" << sourceDeque << '\n';
        std::cout << "2. Скопированный контейнер std::list<Book> (через std::copy):\n" << targetList << '\n';

    } catch (const std::exception& ex) {
        std::cerr << "[Ошибка] " << ex.what() << '\n';
        return 1;
    }

    return 0;
}