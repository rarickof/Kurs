#pragma once
#include "Rubles.hpp"

#include <concepts>
#include <span>
#include <stdexcept>

// шаблонная функция с ограничением типа концептом.

template<typename T>

// Концепт — именованное требование к типу, проверяется при компиляции.
// Numeric: тип целочисленный или с плавающей точкой.
// std::integral и std::floating_point — готовые концепты из <concepts>

concept Numeric = std::integral<T> || std::floating_point<T>;

// Какую долю part составляет от whole, в процентах: Percent(3, 12) - это 25.

// Например, доля занятых номеров: Percent(занято, всего_номеров).
// Шаблонная функция: не метод класса, а свободная функция, которая вычисляет значение
// из значимых типов (чисел). Компилятор выводит T из аргументов и создаёт отдельную версию кода
// на каждый тип (инстанцирование): 
// Percent(3, 12) создаёт Percent<int>, а Percent(1.5, 6.0) - Percent<double>.

// Бросает std::invalid_argument, если whole равно 0 (деление на ноль).

// Целое в процентах: 100 % - это вся величина whole
constexpr double FULL_PERCENTS = 100.0;

template<Numeric T>
[[nodiscard]] double Percent(T part, T whole)
{
    if (whole == 0)
    {
        throw std::invalid_argument{ "Percent: whole == 0" };
    }
    return FULL_PERCENTS * static_cast<double>(part) / static_cast<double>(whole);
}


// лр7: сумма денег из любого непрерывного хранилища: вектора, массива или их части.
// std::span - «окно» на чужие элементы, лежащие подряд: он ничего не копирует и ничем не владеет.
// Окно не должно жить дольше контейнера, на который смотрит. Со std::list не работает.
// Суммирование — обычный обход: подходящего алгоритма суммирования в списке лр7 нет,
// а std::accumulate в памятке не показан.
[[nodiscard]] inline Rubles Total(std::span<const Rubles> amounts)
{
    Rubles sum{};
    for (const Rubles amount : amounts)
    {
        sum += amount;   // operator+= у Rubles (лр 6)
    }
    return sum;
}

