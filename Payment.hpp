#pragma once
#include "Rubles.hpp"
#include <string>
#include <variant>

// ЛР7 п.4: способ оплаты счёта гостя.
// Значение хранит РОВНО ОДНО из трёх перечисленных типов, у каждого свои данные.
// Иерархия классов (ЛР 5) здесь не нужна: набор способов фиксирован,
// а операции над ними добавляются (печать, подсчёт суммы, поиск) —
// новая операция это ещё один std::visit, сами структуры не меняются.

// Наличные: сумма счёта и сколько гость внёс. Сдача = given - amount
struct CashPayment
{
    Rubles amount{};
    Rubles given{};
};

// Карта: сумма и последние четыре цифры (полный номер хранить нельзя)
struct CardPayment
{
    Rubles amount{};
    std::string lastDigits{};
};

// Списание: денег гость не вносит, есть только причина (компенсация, бонусы)
struct WriteOff
{
    std::string reason{};
};

// Один тип, который умеет быть любым из трёх
using Payment = std::variant<CashPayment, CardPayment, WriteOff>;

// std::visit принимает ОДИН обработчик, а лямбд у нас три.
// Overloaded наследуется от всех лямбд сразу и делает их operator() перегрузками
// одного функционального объекта. Компилятор превращает лямбду в класс с operator(),
// поэтому от них можно наследоваться.
template<typename... Handlers>
struct Overloaded : Handlers...
{
    using Handlers::operator()...;
};

// Вывод типов для записи Overloaded{ лямбда1, лямбда2, лямбда3 }
template<typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;

