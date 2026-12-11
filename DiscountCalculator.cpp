#include "DiscountCalculator.hpp"
#include <stdexcept>

DiscountCalculator::DiscountCalculator(std::function<Rubles(Rubles)> rule)
    : m_rule{ std::move(rule) }
{
    if (!m_rule)
    {
        throw std::invalid_argument{ "не задано правило скидки" };
    }
}

void DiscountCalculator::SetRule(std::function<Rubles(Rubles)> rule)
{
    if (!rule)
    {
        throw std::invalid_argument{ "не задано правило скидки" };
    }
    m_rule = std::move(rule);   // прежнее правило уничтожается автоматически
}

Rubles DiscountCalculator::DiscountFor(Rubles bill) const
{
    // Калькулятор сам скидку не считает: поручает расчёт тому, что лежит в поле
    return m_rule(bill);
}

Rubles DiscountCalculator::TotalFor(Rubles bill) const
{
    return bill - DiscountFor(bill);   // operator- из ЛР 6
}
