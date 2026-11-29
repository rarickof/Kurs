#pragma once

#include "BaseRoom.hpp"

// Эконом-номер: самая дешёвая категория, услуги в стоимость не включены.
class EconomyRoom : public BaseRoom 
{
private:
    //немедленная инициализация неизменяемого общего значения
    static constexpr int MIN_STAY_NIGHTS = 1;  // минимальный срок
public:
    // Создаёт эконом-номер (проверка данных - в конструкторе BaseRoom)
    EconomyRoom(int number, double basePrice);

    ~EconomyRoom() noexcept override = default;

    // Переопределение (позднее связывание): стоимость = ночи * цена за ночь.
    // Бросает MinStayViolation, если ночей меньше минимального срока
    [[nodiscard]] double CalculateCost(int nights) const override;

    // Описание номера: описание базового класса плюс категория (дополнение)
    [[nodiscard]] std::string GetDescription() const override;

    // Возвращает копию этого номера (глубокое копирование)
    [[nodiscard]] std::unique_ptr<BaseRoom> Clone() const override;

    //Раннее связывание, метод скрывает BaseRoom::GetKind
    [[nodiscard]] std::string GetKind() const // невиртуальный
    {
        return " эконом-номер";
    }
};
