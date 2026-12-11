using System;

namespace KursVar_2
{
    // ЛР7: способ оплаты счёта. В C++ это std::variant<CashPayment, CardPayment, WriteOff>,
    // в C# — abstract record и наследники
    // record — значимый по смыслу тип: компилятор сам создаёт Equals, GetHashCode и ToString,
    // сравнивая по содержимому. abstract — нельзя создать «просто оплату».
    public abstract record Payment;

    // Наличные: сумма счёта и сколько гость внёс. Сдача = Given - Amount
    public sealed record CashPayment(Rubles Amount, Rubles Given) : Payment;

    // Карта: сумма и последние четыре цифры (полный номер хранить нельзя)
    public sealed record CardPayment(Rubles Amount, string LastDigits) : Payment;

    // Списание: денег гость не вносит, есть только причина (компенсация, бонусы)
    public sealed record WriteOff(string Reason) : Payment;
}