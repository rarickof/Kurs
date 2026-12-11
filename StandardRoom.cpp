#include "StandardRoom.hpp"

#include "DomainExceptions.hpp"

#include <iostream>


StandardRoom::StandardRoom(int number, double basePrice)
    : BaseRoom{ number, basePrice }
{
    std::cout << "StandardRoom() создан: номер " << number << "\n";
}

// Стоимость проживания: цена за ночь * количество ночей
double StandardRoom::CalculateCost(int nights) const
{
    // Правило минимального срока проверяется для каждой категории
    if (nights < MIN_STAY_NIGHTS)
    {
        throw MinStayViolation{ GetNumber(), MIN_STAY_NIGHTS, nights };
    }
    return nights * GetPricePerNight();
}

// Дополнение: описание базового класса плюс категория
std::string StandardRoom::GetDescription() const
{
    return BaseRoom::GetDescription() + ", категория: Стандарт";
}

std::unique_ptr<BaseRoom> StandardRoom::Clone() const
{
    return std::make_unique<StandardRoom>(*this); // Копирование всех полей
}

