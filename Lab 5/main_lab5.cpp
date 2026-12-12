#include <algorithm>
#include <cstddef>
#include <deque>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <set>
#include <string>
#include <unordered_set>
#include <utility>

class Book {
private:
    std::string author;     // ФИО автора
    std::string title;      // Название книги
    std::string publisher;  // Издательство
    int year;               // Год издания
    int pages;              // Число страниц

public:
    // 1. Конструктор по умолчанию
    Book() : author(""), title(""), publisher(""), year(0), pages(0) {}

    // 2. Параметризованный конструктор
    Book(std::string author, std::string title, std::string publisher, int year, int pages)
        : author(std::move(author)),
          title(std::move(title)),
          publisher(std::move(publisher)),
          year(year),
          pages(pages) {}

    // 3. Специальные функции-члены (Rule of Zero: все поля управляются автоматически)
    Book(const Book& other) = default;
    Book(Book&& other) noexcept = default;
    Book& operator=(const Book& other) = default;
    Book& operator=(Book&& other) noexcept = default;
    ~Book() = default;

    // Геттеры для доступа к полям
    const std::string& getAuthor() const { return author; }
    const std::string& getTitle() const { return title; }
    const std::string& getPublisher() const { return publisher; }
    int getYear() const { return year; }
    int getPages() const { return pages; }

    // Оператор сравнения "меньше" для сортировки по ФИО автора
    // (используется в std::sort в ЛР4 и в упорядоченном контейнере std::set в ЛР5)
    bool operator<(const Book& other) const {
        if (author != other.author) return author < other.author;
        if (title != other.title) return title < other.title;
        if (publisher != other.publisher) return publisher < other.publisher;
        if (year != other.year) return year < other.year;
        return pages < other.pages;
    }

    // Оператор сравнения на равенство (необходим для std::unordered_set)
    bool operator==(const Book& other) const {
        return author == other.author &&
               title == other.title &&
               publisher == other.publisher &&
               year == other.year &&
               pages == other.pages;
    }

    // Перегруженная операция вставки в поток вывода
    friend std::ostream& operator<<(std::ostream& os, const Book& book) {
        os << "Автор: " << book.author
           << " | Название: \"" << book.title << "\""
           << " | Издательство: " << book.publisher
           << " | Год: " << book.year
           << " | Страниц: " << book.pages;
        return os;
    }

    // Перегруженная операция извлечения из потока ввода (для чтения из input.txt)
    friend std::istream& operator>>(std::istream& is, Book& book) {
        std::string author, title, publisher;
        int year = 0;
        int pages = 0;

        while (std::getline(is, author) && author.empty()) {}
        if (!is) {
            return is;
        }

        if (!std::getline(is, title)) return is;
        if (!std::getline(is, publisher)) return is;
        if (!(is >> year >> pages)) return is;

        is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        book = Book(std::move(author), std::move(title), std::move(publisher), year, pages);
        return is;
    }
};

// Специализация шаблона std::hash для класса Book (необходима для std::unordered_set)
namespace std {
    template <>
    struct hash<Book> {
        std::size_t operator()(const Book& book) const noexcept {
            std::size_t h1 = std::hash<std::string>{}(book.getAuthor());
            std::size_t h2 = std::hash<std::string>{}(book.getTitle());
            std::size_t h3 = std::hash<std::string>{}(book.getPublisher());
            std::size_t h4 = std::hash<int>{}(book.getYear());
            std::size_t h5 = std::hash<int>{}(book.getPages());

            // Комбинирование хешей полей (аналог boost::hash_combine)
            std::size_t seed = h1;
            seed ^= h2 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            seed ^= h3 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            seed ^= h4 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            seed ^= h5 + 0x9e3779b9 + (seed << 6) + (seed >> 2);
            return seed;
        }
    };
}  // namespace std

// Вспомогательная шаблонная функция для вывода любого контейнера в поток
template <typename Container>
void printContainer(std::ostream& os, const Container& container, const std::string& header) {
    os << "=== " << header << " ===\n";
    if (container.empty()) {
        os << "(контейнер пуст)\n\n";
        return;
    }
    int index = 1;
    for (const auto& item : container) {
        os << index++ << ". " << item << '\n';
    }
    os << '\n';
}

int main() {
    // 1. Открытие входного и выходного файлов
    std::ifstream fin("input.txt");
    if (!fin.is_open()) {
        std::cerr << "Ошибка: не удалось открыть файл input.txt\n";
        return 1;
    }

    std::ofstream fout("output.txt");
    if (!fout.is_open()) {
        std::cerr << "Ошибка: не удалось открыть файл output.txt\n";
        return 1;
    }

    // 2. Чтение исходных данных из input.txt
    //    Добавляем объекты в контейнеры из ЛР4 (std::deque) и ЛР5 (std::set, std::unordered_set)
    std::deque<Book> booksDeque;
    std::set<Book> booksSet;
    std::unordered_set<Book> booksUnorderedSet;

    Book tempBook;
    while (fin >> tempBook) {
        booksDeque.push_back(tempBook);
        booksSet.insert(tempBook);
        booksUnorderedSet.insert(tempBook);
    }
    fin.close();

    // 3. Вывод результатов работы в выходной файл output.txt и на экран для контроля
    printContainer(fout, booksDeque, "Исходный контейнер из ЛР4 (std::deque<Book>) до сортировки");
    printContainer(std::cout, booksDeque, "Исходный контейнер из ЛР4 (std::deque<Book>) до сортировки");

    // 4. ЛР5: Вывод упорядоченного множества std::set<Book> (автоматическая сортировка по ФИО автора)
    printContainer(fout, booksSet, "ЛР5: Упорядоченный контейнер std::set<Book> (сортировка по ФИО автора)");
    printContainer(std::cout, booksSet, "ЛР5: Упорядоченный контейнер std::set<Book> (сортировка по ФИО автора)");

    // 5. ЛР5: Вывод неупорядоченного множества std::unordered_set<Book> (хеш-таблица)
    printContainer(fout, booksUnorderedSet, "ЛР5: Неупорядоченный контейнер std::unordered_set<Book>");
    printContainer(std::cout, booksUnorderedSet, "ЛР5: Неупорядоченный контейнер std::unordered_set<Book>");

    // 6. Сохранение функциональности ЛР4 (std::copy в std::list и std::sort для std::deque)
    std::list<Book> booksList;
    std::copy(booksDeque.begin(), booksDeque.end(), std::back_inserter(booksList));
    std::sort(booksDeque.begin(), booksDeque.end());

    printContainer(fout, booksDeque, "ЛР4: Отсортированный std::deque<Book> после std::sort");
    printContainer(fout, booksList, "ЛР4: Скопированный std::list<Book> после std::copy");

    fout.close();
    std::cout << "Обработка успешно завершена. Результаты также записаны в output.txt.\n";
    return 0;
}
