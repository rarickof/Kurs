#pragma once

// Интерфейс объекта поведения: правило отмены бронирования.
// Бронирование (Booking) не решает само, сколько стоит отмена, а поручает расчёт
// объекту, реализующему этот интерфейс. Подставили другой объект - изменилось поведение.
class ICancellationPolicy
{
public:
    virtual ~ICancellationPolicy() noexcept = default;

    // Штраф в рублях за отмену брони.
    // hoursBeforeArrival - за сколько часов до заезда отменяют, nightPrice - цена одной ночи
    [[nodiscard]] virtual double PenaltyFor(int hoursBeforeArrival, double nightPrice) const = 0;
};

