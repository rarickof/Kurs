#pragma once

#include "BaseRoom.hpp"
#include "IIncludedServices.hpp"

#include <string_view>

// Номер «Люкс»: в стоимость включены завтрак и парковка, минимальный срок - 2 ночи.
// final - запрет на наследование.
// Множественное наследование: BaseRoom + IIncludedServices (контракт).
class LuxuryRoom final : public BaseRoom, public IIncludedServices
{
private:
    //немедленная инициализация неизменяемого общего значения
    // constexpr вычисления на этапе компиляции
    static constexpr int MIN_STAY_NIGHTS = 2;        // минимальный срок проживания
    static constexpr double LUXURY_MARKUP = 1.5;    // наценка за премиум-обслуживание
public:
    // Создаёт номер «Люкс» (проверка данных - в конструкторе BaseRoom)
    LuxuryRoom(int number, double basePrice);

    ~LuxuryRoom() noexcept override = default;

    // Переопределение: стоимость = ночи * цена * наценка за премиум-обслуживание.
    // Бросает MinStayViolation, если ночей меньше двух (раньше - сообщение и 0.0)
    [[nodiscard]] double CalculateCost(int nights) const override;

    // Замена: описание номера «Люкс» полностью заменяет описание базового класса
    [[nodiscard]] std::string GetDescription() const override;

    // Возвращает копию этого номера (глубокое копирование)
    [[nodiscard]] std::unique_ptr<BaseRoom> Clone() const override;

    // Реализация метода интерфейса IIncludedServices:
    // в стоимость «Люкса» входят завтрак и парковка
    [[nodiscard]] bool IncludesService(std::string_view serviceName) const override
    {
        return serviceName == "Завтрак" || serviceName == "Парковка";
    }
};

