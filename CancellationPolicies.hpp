#pragma once

#include "ICancellationPolicy.hpp"

// Реализации объекта поведения «правило отмены брони».

// Стандарт: бесплатно не позднее чем за 48 ч, иначе — полная стоимость ночи
class StandardCancellation final : public ICancellationPolicy
{
private:
    static constexpr int FREE_CANCEL_HOURS = 48;

public:
    // Возвращает 0, если до заезда осталось не меньше 48 ч, иначе цену одной ночи
    [[nodiscard]] double PenaltyFor(int hoursBeforeArrival, double nightPrice) const override
    {
        return hoursBeforeArrival >= FREE_CANCEL_HOURS ? 0.0 : nightPrice;
    }
};

// Эконом: бесплатно не позднее чем за 24 ч, иначе - половина стоимости ночи
class EconomyCancellation final : public ICancellationPolicy
{
private:
    static constexpr int FREE_CANCEL_HOURS = 24;
    // Исправлено: было int = 0.5 (дробная часть отбрасывалась, штраф всегда был 0)
    static constexpr double HALF_COST_OF_NIGHT = 0.5;

public:
    // Возвращает 0, если до заезда осталось не меньше 24 ч, иначе половину цены ночи
    [[nodiscard]] double PenaltyFor(int hoursBeforeArrival, double nightPrice) const override
    {
        return hoursBeforeArrival >= FREE_CANCEL_HOURS ? 0.0 : nightPrice * HALF_COST_OF_NIGHT;
    }
};

// Промо-акция: отмена бесплатна в любой момент
class FreeCancellation final : public ICancellationPolicy
{
public:
    // Штраф всегда 0 (правило не смотрит ни на срок, ни на цену - имена параметров не нужны)
    [[nodiscard]] double PenaltyFor(int /*hoursBeforeArrival*/, double /*nightPrice*/) const override
    {
        return 0.0;
    }
};

