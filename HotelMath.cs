using System;
using System.Collections.Generic;
using System.Numerics;

namespace KursVar_2
{
    public static class HotelMath
    {
        // Целое в процентах: 100 % - это вся величина whole
        private const double FULL_PERCENTS = 100.0;

        // лр6: обобщённый метод с ограничением (аналог шаблонной функции Percent)
        public static double Percent<T>(T part, T whole) where T : INumber<T>
        {
            if (whole == T.Zero)
            {
                throw new ArgumentException("Percent: whole == 0");
            }
            return FULL_PERCENTS * double.CreateChecked(part) / double.CreateChecked(whole);
        }

        // лр6, аналог friend: функция вне структуры читает её internal-свойство Kopecks
        public static string FormatReceipt(Rubles amount)
            => $"К оплате: {amount.Kopecks / 100} руб. {amount.Kopecks % 100:D2} коп.";

        // лр7: сумма денег из любого непрерывного хранилища — массива или его части.
        // ReadOnlySpan<Rubles> — аналог std::span<const Rubles>: «окно» на чужие элементы,
        // ничего не копирует и ничем не владеет; не должно жить дольше источника.
        // С LinkedList не работает: элементы списка не лежат подряд.
        // Суммирование — обычный обход: подходящего алгоритма в списке памятки нет
        public static Rubles Total(ReadOnlySpan<Rubles> amounts)
        {
            Rubles sum = new Rubles();
            foreach (Rubles amount in amounts)
            {
                sum += amount;   // компилятор разворачивает в sum = sum + amount
            }
            return sum;
        }

        // лр7: обобщённых лямбд в C# нет (у лямбды один конкретный тип параметра).
        // Замена — обобщённый метод: один текст на все типы элементов.
        // Аналог обобщённой лямбды [](const auto& container) из C++
        public static void PrintAll<T>(IEnumerable<T> items)
        {
            foreach (T item in items)
            {
                Console.Write($"{item}; ");
            }
            Console.WriteLine();
        }
    }
}