#include "report.hpp"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <stdexcept>

namespace {
void chart(std::ostream& out, const Row* rows, std::size_t count, bool memory) {
    const auto value = [memory](Sample sample) {
        return memory ? static_cast<double>(sample.bytes) : sample.micros;
    };
    out << "<h2>" << (memory ? "Пиковая память, байты" : "Время, мкс")
        << "</h2><p>Длина полос нормирована отдельно для каждой строки. "
           "Подписи показывают абсолютные значения.</p>"
           "<svg viewBox='0 0 860 " << count * 56 << "' role='img' aria-label='"
        << (memory ? "Сравнение памяти" : "Сравнение времени") << "'>";
    for (std::size_t i = 0; i < count; ++i) {
        const auto& row = rows[i];
        const double raw = value(row.raw);
        const double smart = value(row.smart);
        const double max = std::max({raw, smart, 0.001});
        const int y = static_cast<int>(i * 56);
        out << "<text x='0' y='" << y + 25 << "'>" << row.count << "</text>";
        const auto bar = [&](double v, int top, const char* color) {
            const double width = 550 * v / max;
            out << "<rect x='100' y='" << top << "' width='" << width
                << "' height='15' fill='" << color << "'/>"
                << "<text x='" << 108 + width << "' y='" << top + 12
                << "'>" << std::setprecision(memory ? 0 : 3) << v << "</text>";
        };
        bar(raw, y + 3, "#2860a0");
        bar(smart, y + 22, "#a34722");
    }
    out << "</svg>";
}
}

void writeReport(const Row* rows, std::size_t count) {
    std::ofstream report("report.html", std::ios::binary);
    report.imbue(std::locale::classic());
    report << std::fixed << R"HTML(<!doctype html>
<html lang="ru"><meta charset="utf-8"><title>Лабораторная работа №1</title>
<style>
body{font:16px system-ui;color:#172033;max-width:920px;margin:40px auto;padding:0 24px}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}
th,td{padding:8px;border-bottom:1px solid #cbd3df;text-align:right}
th{background:#edf2f8} svg{width:100%;font:14px system-ui}
</style>
<h1>Умный указатель с подсчётом ссылок</h1>
<p>Выбран вариант с централизованным хранением. Фабрика makeSmrt создаёт объект
в записи общего реестра. Указатель хранит адрес записи и адрес доступного
подобъекта. Преобразование Derived → Base корректирует адрес подобъекта,
а запись сохраняет функцию уничтожения исходного типа. Последний владелец
удаляет запись и объект. Sequence хранит владельцев и возвращает копию владельца
при доступе по индексу. Добавление в Sequence имеет амортизированную сложность O(1).
Создание записи, копирование указателя и исключение записи из реестра занимают O(1)
без учёта работы конструктора, деструктора и распределителя памяти.</p>
<p>Дополнительные классы проверяются отдельными функциональными тестами.
UnqPtr передаёт единоличное владение, ShrdPtr хранит владельца в общей записи,
а MemorySpan выдаёт независимые копии через get и copy или курсор к исходному
массиву через locate. MsPtr проверяет смещения до вычисления адреса.
Таблица и графики ниже относятся к централизованному варианту SmrtPtr.</p>
<p>Обе реализации создают N объектов, обходят массив указателей, вычисляют
контрольную сумму и освобождают объекты. Время охватывает весь этот цикл.
Для каждой серии выполнен прогрев и взята медиана семи запусков с чередованием
порядка. Память измерена при заполненном массиве по числу живых объектов
и размеру записей и слотов. Служебные данные распределителя и выравнивание его
блоков в расчёт не входят.</p>
<table><thead><tr><th>Объекты</th><th>Обычные, мкс</th><th>SmrtPtr, мкс</th>
<th>Обычные, байт</th><th>SmrtPtr, байт</th></tr></thead><tbody>
)HTML";
    for (std::size_t i = 0; i < count; ++i) {
        const auto& row = rows[i];
        report << std::setprecision(3) << "<tr><td>" << row.count << "</td><td>"
               << row.raw.micros << "</td><td>" << row.smart.micros << "</td><td>"
               << row.raw.bytes << "</td><td>" << row.smart.bytes << "</td></tr>\n";
    }
    report << "</tbody></table><p><strong style='color:#2860a0'>Обычные указатели</strong>"
              " · <strong style='color:#a34722'>SmrtPtr</strong></p>";
    chart(report, rows, count, false);
    chart(report, rows, count, true);
    const auto& largest = rows[count - 1];
    report << std::setprecision(2) << "<p>При " << largest.count
           << " объектах цикл занял " << largest.smart.micros / 1000
           << " мс для SmrtPtr и " << largest.raw.micros / 1000
           << " мс для обычных указателей. Учтённая память выросла в "
           << static_cast<double>(largest.smart.bytes) / largest.raw.bytes << " раза.</p>";
    report << R"HTML(
<h2>Проверка освобождения памяти</h2>
<p>После каждого замера счётчик живых объектов равен нулю, а реестр пуст.
Функциональные тесты дополнительно проверяют вызов деструктора производного типа,
преобразования при множественном наследовании, пустые указатели, границы контейнера,
перемещение, самоприсваивание и исключение в конструкторе объекта.</p>
<p>Расход памяти растёт линейно. Дополнительные байты приходятся на запись
реестра и второй адрес в каждом слоте. Измеренное время зависит от размера
выборки и работы распределителя. Циклы из владеющих ссылок требуют отдельного
механизма разрыва. Реализация рассчитана на один поток.</p>
</html>
)HTML";
    report.close();
    if (!report) throw std::runtime_error("could not write report.html");
    std::cout << "Benchmark checks passed. Results: report.html\n";

}

