#pragma once
#include "Rubles.hpp"
#include <functional>
#include <utility>

// ЛР7 п.6: поведение объекта хранится в поле std::function и задаётся лямбдой.
// Калькулятор скидки при оплате счёта. Правило — одна функция
// «сумма счёта -> сумма скидки», поэтому отдельный класс на каждое правило не нужен

class DiscountCalculator
{
private:
    // std::function<Rubles(Rubles)> хранит все, что можно вызвать с Rubles и получить
    // Rubles: лямбду, обычную функцию, функциональный объект. Это обёртка со стиранием
    // типа: конкретный тип вызываемого объекта снаружи не виден.
    // Пустой std::function при вызове бросает std::bad_function_call
    std::function<Rubles(Rubles)> m_rule{};

public:
    // Задаёт правило при создании (статическое конфигурирование).
    // Бросает std::invalid_argument, если правило пустое: объект без правила не создаётся
    explicit DiscountCalculator(std::function<Rubles(Rubles)> rule);

    // Заменяет правило во время работы (динамическое конфигурирование).
    // Проверка идёт до изменения: при ошибке остаётся прежнее правило (строгая гарантия)
    void SetRule(std::function<Rubles(Rubles)> rule);

    // Скидка по текущему правилу
    [[nodiscard]] Rubles DiscountFor(Rubles bill) const;

    // Сумма к оплате: счёт минус скидка
    [[nodiscard]] Rubles TotalFor(Rubles bill) const;
};
