#pragma once

#include "DomainExceptions.hpp"

#include <cmath>
#include <compare>
#include <stdexcept>
#include <ostream>    // std::ostream
#include <iomanip>    // std::setw, std::setfill


// значимый класс «денежная сумма».
// Цены и штрафы в лр 2-5 были числами double, а деньги в вещественных числах хранить нельзя:
// 0.1 + 0.2 != 0.3. Поэтому сумма хранится в копейках одним целым числом.
// Класс показывает три приёма:
//   - перегрузку операторов: +=, *=, +, *, а также все шесть сравнений;
//   - дружественную функцию: operator<< (выводу нужен доступ к закрытым копейкам);
//   - значимый тип: объект маленький, копируется целиком и передаётся по значению.
class Rubles
{
private:
    // Сколько копеек в одном рубле: суммы хранятся в копейках
    static constexpr int KOPECKS_PER_RUBLE = 100;

    // Самая крупная допустимая копейка: копеек не бывает больше 99
    static constexpr int MAX_KOPECKS = 99;

    long long m_kopecks{ 0 }; // Сумма в копейках; закрытое поле, снаружи его не видно

public:
    // Нулевая сумма: 0 руб. 00 коп.
    Rubles() = default;

    // Сумма из рублей и копеек: Rubles{ 250, 50 } - это 250 руб. 50 коп.
    // explicit запрещает неявное превращение числа в сумму
    // Бросает InvalidMoneyData: рубли < 0 или копейки вне диапазона 0..99
    explicit Rubles(long long rubles, int kopecks = 0)
        : m_kopecks{ rubles * KOPECKS_PER_RUBLE + kopecks }
    {
        if (rubles < 0 || kopecks < 0 || kopecks > MAX_KOPECKS)
        {
            throw InvalidMoneyData{ rubles, kopecks };
        }
    }

    // Сумма прямо из копеек: Rubles::FromKopecks(12050) - это 120 руб. 50 коп.
    // Здесь нет проверки диапазона, поэтому именно так получаются промежуточные
    // и отрицательные значения (например, разность двух сумм)
    [[nodiscard]] static Rubles FromKopecks(long long kopecks)
    {
        Rubles result;
        result.m_kopecks = kopecks;
        return result;
    }

    [[nodiscard]] static Rubles FromAmount(double amount)
    {
        // llround округление числа с плавающей точкой до ближайшего целого
        return FromKopecks(std::llround(amount * KOPECKS_PER_RUBLE));
    }

    /*===== составные операторы - методы =====*/
    // Составные операторы меняют левый объект, поэтому они методы класса и возвращают ссылку
    // на него (*this): это позволяет писать цепочки a += b += c.

    // Прибавляет сумму к этой: total += Rubles{ 0, 99 };
    Rubles& operator+=(Rubles other)
    {
        m_kopecks += other.m_kopecks;
        return *this;
    }

    // Умножает сумму на целое число (например, цена за ночь на число ночей): price *= 3;
    Rubles& operator*=(int count)
    {
        m_kopecks *= count;
        return *this;
    }

    /*===== Бинарные операторы — свободные функции =====*/

    // Обычные бинарные операторы создают новый объект, а оба операнда в них равноправны,
    // поэтому это свободные функции (друзья, определённые прямо в классе). Они выражены через
    // составные операторы: правило сложения написано в одном месте.
    // Если бы operator* был методом, "price * 12" скомпилировалось бы, а "12 * price" - нет.

    // Сумма двух сумм: fine + deposit
    friend Rubles operator+(Rubles left, Rubles right)
    {
        left += right;
        return left;
    }

    // Разность сумм: сдача = внесено - сумма счёта.
    // Выражена через FromKopecks, поэтому результат может быть отрицательным
    // (гость внёс меньше, чем нужно) — это корректное значение, а не ошибка
    friend Rubles operator-(Rubles left, Rubles right)
    {
        return FromKopecks(left.m_kopecks - right.m_kopecks);
    }

    // Сумма, умноженная на число: price * nights
    friend Rubles operator*(Rubles price, int count)
    {
        price *= count;
        return price;
    }

    // То же с числом слева: nights * price (оператор симметричен)
    friend Rubles operator*(int count, Rubles price)
    {
        return price * count;
    }

    // Деление суммы на целое число: скидка 10% = bill / 10, счёт поровну на троих.
    // Бросает std::invalid_argument при делителе 0
    friend Rubles operator/(Rubles amount, int divisor)
    {
        if (divisor == 0)
        {
            throw std::invalid_argument{ "деление суммы на ноль" };
        }
        return FromKopecks(amount.m_kopecks / divisor);
    }

    // operator<=> ("космический корабль", C++20) с = default сравнивает поля по порядку объявления,
    // то есть здесь - копейки. Компилятор сам выводит из него <, <=, >, >=, а также объявляет
    // defaulted operator==, поэтому работают и == с !=. Порядок и равенство идут по одному
    // и тому же полю - они не противоречат друг другу.
    [[nodiscard]] auto operator<=>(const Rubles&) const = default;


    /*===== Вывод в поток: друг класса =====*/

    // Оператор вывода не может быть методом: левый операнд у него - поток std::ostream,
    // а не сумма. Значит, это свободная функция. Но ей нужны закрытые копейки,
    // поэтому класс объявляет её другом.
    
    // Определение прямо в классе: такую функцию поиск находит только по типам аргументов (adl),
    // случайные преобразования других типов её не видят.

    // Формат: 371,49 руб. (для отрицательной суммы знак минус стоит перед рублями)
    friend std::ostream& operator<<(std::ostream& out, Rubles money)
    {
        const long long total = money.m_kopecks < 0 ? -money.m_kopecks : money.m_kopecks;
        
        return out << (money.m_kopecks < 0 ? "-" : "") 
            << total / KOPECKS_PER_RUBLE << ","
            //setw следующее число — шириной ровно 2
            << std::setw(2)
            //setfill задать символ, который будет использоваться 
            // для заполнения пустых пространств при выравнивании вывода.
            << std::setfill('0') << total % KOPECKS_PER_RUBLE << std::setfill(' ') << " руб.";
    }
};
