#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <future>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <random>
#include <chrono>
#include <iomanip>

using namespace std;

// Режимы синхронизации вывода
enum class SyncMode {
    NONE,       // Без синхронизации (Часть 1)
    MUTEX_RAW,  // Прямое использование mutex.lock() / unlock() (Часть 2)
    LOCK_GUARD  // Использование блокировки std::lock_guard (Часть 2)
};

// Глобальные объекты синхронизации для Части 2
mutex cout_mtx;               // Мьютекс для синхронизации вывода в консоль
mutex cv_mtx;                 // Мьютекс для условной переменной
condition_variable cv;        // Условная переменная для оповещения главного потока
queue<string> finished_queue; // Очередь имен завершившихся потоков

// Вспомогательная функция заполнения массива случайными вещественными числами
vector<double> generateRandomArray(size_t size, unsigned int seed = 42) {
    vector<double> arr(size);
    mt19937 gen(seed);
    uniform_real_distribution<double> dist(-50.0, 50.0);
    for (size_t i = 0; i < size; ++i) {
        arr[i] = dist(gen);
    }
    return arr;
}

// Сортировка методом прямого обмена («пузырька») на диапазоне [left, right)
void bubbleSort(vector<double>& arr, size_t left, size_t right) {
    if (right <= left + 1) return;
    for (size_t i = left; i < right - 1; ++i) {
        for (size_t j = left; j < right - 1 - (i - left); ++j) {
            if (arr[j] > arr[j + 1]) {
                swap(arr[j], arr[j + 1]);
            }
        }
    }
}

// Единая потоковая функция для всех трех потоков
void sortAndPrintWorker(const string& threadName,
                        vector<double>& arr,
                        size_t left,
                        size_t right,
                        bool useDelay,
                        SyncMode syncMode,
                        bool notifyMain) {
    // 1. Сортировка заданного диапазона массива методом «пузырька»
    bubbleSort(arr, left, right);

    // 2. Печать отсортированного участка массива
    for (size_t i = left; i < right; ++i) {
        if (syncMode == SyncMode::NONE) {
            // Без синхронизации: имя и значение могут перемешаться между потоками
            cout << "\n" << threadName << ": " << flush;
            if (useDelay) {
                this_thread::sleep_for(chrono::milliseconds(10));
            }
            cout << fixed << setprecision(2) << arr[i] << flush;
        }
        else if (syncMode == SyncMode::MUTEX_RAW) {
            // Вариант 1 синхронизации: прямое использование mutex
            cout_mtx.lock();
            cout << "\n" << threadName << ": " << flush;
            if (useDelay) {
                this_thread::sleep_for(chrono::milliseconds(10));
            }
            cout << fixed << setprecision(2) << arr[i] << flush;
            cout_mtx.unlock();
        }
        else if (syncMode == SyncMode::LOCK_GUARD) {
            // Вариант 2 синхронизации: использование RAII-блокировки lock_guard
            lock_guard<mutex> lock(cout_mtx);
            cout << "\n" << threadName << ": " << flush;
            if (useDelay) {
                this_thread::sleep_for(chrono::milliseconds(10));
            }
            cout << fixed << setprecision(2) << arr[i] << flush;
        }
    }

    // 3. Оповещение главного потока о завершении работы через условную переменную (Часть 2)
    if (notifyMain) {
        {
            lock_guard<mutex> lock(cv_mtx);
            finished_queue.push(threadName);
        }
        cv.notify_one();
    }
}

// Ожидание N оповещений от дочерних потоков через условную переменную
void waitForThreads(int expectedCount) {
    int completed = 0;
    while (completed < expectedCount) {
        unique_lock<mutex> lock(cv_mtx);
        cv.wait(lock, [] { return !finished_queue.empty(); });

        while (!finished_queue.empty()) {
            string name = finished_queue.front();
            finished_queue.pop();
            completed++;

            // Синхронизируем вывод сообщения от главного потока
            lock_guard<mutex> cout_lock(cout_mtx);
            cout << "\n[Главный поток] Получено оповещение о завершении потока: " << name << flush;
        }
    }
}

// ============================================================================
// ЧАСТЬ 1 (Вариант А): Использование std::thread (без синхронизации)
// ============================================================================
void runPart1_Thread(const vector<double>& initialArr, bool useDelay) {
    cout << "\n============================================================" << endl;
    cout << "ЧАСТЬ 1 (std::thread) | Задержка 10 мс: " << (useDelay ? "ВКЛ" : "ВЫКЛ") << endl;
    cout << "============================================================";

    vector<double> arr = initialArr;
    size_t mid = arr.size() / 2;

    thread t1(sortAndPrintWorker, "thread1", ref(arr), 0, mid, useDelay, SyncMode::NONE, false);
    thread t2(sortAndPrintWorker, "thread2", ref(arr), mid, arr.size(), useDelay, SyncMode::NONE, false);

    t1.join();
    t2.join();

    // Третий поток запускается после завершения первых двух
    thread t3(sortAndPrintWorker, "thread3", ref(arr), 0, arr.size(), useDelay, SyncMode::NONE, false);
    t3.join();

    cout << "\n\n[Главный поток] Работа всех дочерних потоков (std::thread) завершена." << endl;
}

// ============================================================================
// ЧАСТЬ 1 (Вариант Б): Использование std::async и std::future (без синхронизации)
// ============================================================================
void runPart1_Async(const vector<double>& initialArr, bool useDelay) {
    cout << "\n============================================================" << endl;
    cout << "ЧАСТЬ 1 (std::async / std::future) | Задержка 10 мс: " << (useDelay ? "ВКЛ" : "ВЫКЛ") << endl;
    cout << "============================================================";

    vector<double> arr = initialArr;
    size_t mid = arr.size() / 2;

    future<void> f1 = async(launch::async, sortAndPrintWorker, "thread1", ref(arr), 0, mid, useDelay, SyncMode::NONE, false);
    future<void> f2 = async(launch::async, sortAndPrintWorker, "thread2", ref(arr), mid, arr.size(), useDelay, SyncMode::NONE, false);

    f1.get();
    f2.get();

    // Третий поток запускается после завершения первых двух
    future<void> f3 = async(launch::async, sortAndPrintWorker, "thread3", ref(arr), 0, arr.size(), useDelay, SyncMode::NONE, false);
    f3.get();

    cout << "\n\n[Главный поток] Работа всех дочерних потоков (std::async) завершена." << endl;
}

// ============================================================================
// ЧАСТЬ 2: Синхронизация вывода (mutex / lock_guard) + condition_variable
// ============================================================================
void runPart2_Synchronized(const vector<double>& initialArr, SyncMode mode, const string& modeName) {
    cout << "\n============================================================" << endl;
    cout << "ЧАСТЬ 2 (" << modeName << " + condition_variable) | Задержка 10 мс: ВКЛ" << endl;
    cout << "============================================================";

    vector<double> arr = initialArr;
    size_t mid = arr.size() / 2;

    // Запускаем первые два потока
    thread t1(sortAndPrintWorker, "thread1", ref(arr), 0, mid, true, mode, true);
    thread t2(sortAndPrintWorker, "thread2", ref(arr), mid, arr.size(), true, mode, true);

    // Главный поток ждет оповещений от первых двух потоков через condition_variable
    waitForThreads(2);
    t1.join();
    t2.join();

    // Запускаем третий поток для финальной сортировки всего массива
    thread t3(sortAndPrintWorker, "thread3", ref(arr), 0, arr.size(), true, mode, true);

    // Главный поток ждет оповещения от третьего потока
    waitForThreads(1);
    t3.join();

    cout << "\n\n[Главный поток] Все дочерние потоки завершили работу (синхронизировано)." << endl;
}

int main() {
    setlocale(LC_ALL, "Russian");

    const size_t ARRAY_SIZE = 10; // Размер массива (четный для ровного деления пополам)
    vector<double> initialArr = generateRandomArray(ARRAY_SIZE);

    cout << "Исходный массив (" << ARRAY_SIZE << " элементов): ";
    for (double val : initialArr) {
        cout << fixed << setprecision(2) << val << " ";
    }
    cout << endl;

    // --- ЧАСТЬ 1 ---
    // 1. std::thread без задержки и с задержкой 10 мс
    runPart1_Thread(initialArr, false);
    runPart1_Thread(initialArr, true);

    // 2. std::async / std::future с задержкой 10 мс
    runPart1_Async(initialArr, true);

    // --- ЧАСТЬ 2 ---
    // 1. Синхронизация с помощью mutex (lock / unlock) + condition_variable
    runPart2_Synchronized(initialArr, SyncMode::MUTEX_RAW, "std::mutex");

    // 2. Синхронизация с помощью блокировки (std::lock_guard) + condition_variable
    runPart2_Synchronized(initialArr, SyncMode::LOCK_GUARD, "std::lock_guard");

    return 0;
}