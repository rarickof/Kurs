#include "EconomyRoom.hpp"

#include "DomainExceptions.hpp"

#include <iostream>

EconomyRoom::EconomyRoom(int number, double basePrice)
    : BaseRoom{ number, basePrice }
{
    std::cout << "EconomyRoom() создан: номер " << number << "\n";
}

// Стоимость проживания: цена за ночь * количество ночей
double EconomyRoom::CalculateCost(int nights) const
{
    // Правило минимального срока теперь проверяется для каждой категории
    if (nights < MIN_STAY_NIGHTS)
    {
        throw MinStayViolation{ GetNumber(), MIN_STAY_NIGHTS, nights };
    }
    return nights * GetPricePerNight();
}

// Дополнение: описание базового класса плюс категория
std::string EconomyRoom::GetDescription() const
{
    return BaseRoom::GetDescription() + ", категория: Эконом";
}

std::unique_ptr<BaseRoom> EconomyRoom::Clone() const
{
    return std::make_unique<EconomyRoom>(*this); // Копирование всех полей
}

