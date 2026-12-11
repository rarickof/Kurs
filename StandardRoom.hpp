#pragma once

#include "BaseRoom.hpp"
#include "IIncludedServices.hpp"

#include <string_view>

// Стандартный номер: в стоимость включён завтрак.
// Множественное наследование: один базовый класс с состоянием (BaseRoom)
// плюс интерфейс (IIncludedServices)
class StandardRoom : public BaseRoom, public IIncludedServices
{
private:
    //немедленная инициализация неизменяемого общего значения
    static constexpr int MIN_STAY_NIGHTS = 1;  // минимальный срок
public:
    StandardRoom(int number, double basePrice);

    ~StandardRoom() noexcept override = default;

    // Переопределение (позднее связывание): стоимость = ночи * цена за ночь.
    // Бросает MinStayViolation, если ночей меньше минимального срока
    [[nodiscard]] double CalculateCost(int nights) const override;

    // Описание номера: описание базового класса плюс категория
    [[nodiscard]] std::string GetDescription() const override;

    // Возвращает копию этого номера (глубокое копирование)
    [[nodiscard]] std::unique_ptr<BaseRoom> Clone() const override;

    // Реализация метода интерфейса IIncludedServices:
    // в стоимость Стандарта входит завтрак (string_view - ссылка на строку без копирования)
    bool IncludesService(std::string_view serviceName) const override
    {
        return serviceName == "Завтрак";
    }
};

