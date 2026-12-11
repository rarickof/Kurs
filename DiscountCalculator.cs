using System;

namespace KursVar_2
{
    // ЛР7: поведение объекта хранится в поле делегата Func<Rubles, Rubles> и задаётся лямбдой.
    // Func<T, TResult> — аналог std::function<Rubles(Rubles)>: хранит лямбду или обычный метод.
    // В отличие от C++, пустой делегат при вызове бросает NullReferenceException,
    // а не std::bad_function_call, поэтому проверка нужна своя.
    public class DiscountCalculator
    {
        private Func<Rubles, Rubles> _rule;

        // Статическое конфигурирование: правило задаётся при создании.
        // Бросает ArgumentException, если правило не задано
        public DiscountCalculator(Func<Rubles, Rubles> rule)
        {
            if (rule == null)
            {
                throw new ArgumentNullException(nameof(rule), "не задано правило скидки");
            }
            _rule = rule;
        }

        // Динамическое конфигурирование: замена правила во время работы.
        // Проверка до изменения — при ошибке остаётся прежнее правило (строгая гарантия)
        public void SetRule(Func<Rubles, Rubles> rule)
        {
            if (rule == null)
            {
                throw new ArgumentNullException(nameof(rule), "не задано правило скидки");
            }
            _rule = rule;
        }

        // Калькулятор сам скидку не считает: поручает расчёт тому, что лежит в поле
        public Rubles DiscountFor(Rubles bill) => _rule(bill);

        // Сумма к оплате: счёт минус скидка
        public Rubles TotalFor(Rubles bill) => bill - DiscountFor(bill);
    }
}