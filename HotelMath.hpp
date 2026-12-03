#pragma once
#include <concepts>
#include <stdexcept>

// шаблонная функция с ограничением типа концептом.

template<typename T>

// Концепт — именованное требование к типу, проверяется ПРИ КОМПИЛЯЦИИ.
// Numeric: тип целочисленный или с плавающей точкой.
// std::integral и std::floating_point — готовые концепты из <concepts>,
// Numeric — свой концепт, собранный из них.
concept Numeric = std::integral<T> || std::floating_point<T>;

// Какую долю part составляет от whole, в процентах: Percent(3, 12) - это 25.

// Например, доля занятых номеров: Percent(занято, всего_номеров).
// Шаблонная функция: не метод класса, а свободная функция, которая вычисляет значение
// из значимых типов (чисел). Компилятор выводит T из аргументов и создаёт отдельную версию кода
// на каждый тип (инстанцирование): 
// Percent(3, 12) создаёт Percent<int>, а Percent(1.5, 6.0) - Percent<double>.

// Бросает std::invalid_argument, если whole равно 0 (деление на ноль).

template<Numeric T>
[[nodiscard]] double Percent(T part, T whole)
{
    if (whole == 0)
    {
        throw std::invalid_argument{ "Percent: whole == 0" };
    }
    return 100.0 * static_cast<double>(part) / static_cast<double>(whole);
}

// Недопустимые вызовы (не компилируются - ограничение Numeric не выполнено):
//   Percent(std::string{ "3" }, std::string{ "12" });   // строка - не число
//   Percent(Rubles{ 3 }, Rubles{ 12 });                 // сумма - значимый тип, но не число
//   Percent(3, 12.0);                                   // T выводится как int и как double сразу:
