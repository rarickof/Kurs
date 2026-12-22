#include "LuxuryRoom.hpp"

#include "DomainExceptions.hpp"

#include <iostream>

LuxuryRoom::LuxuryRoom(int number, double basePrice)
    : BaseRoom{ number, basePrice }
{
    std::cout << "LuxuryRoom() создан: номер " << number << "\n";
}

// Стоимость проживания: цена * ночи * наценка за премиум-обслуживание
double LuxuryRoom::CalculateCost(int nights) const
{
    // Правило "Люкса": меньше двух ночей бронировать нельзя.
    if (nights < MIN_STAY_NIGHTS)
    {
        throw MinStayViolation{ GetNumber(), MIN_STAY_NIGHTS, nights };
    }
    return (nights * GetPricePerNight()) * LUXURY_MARKUP;
}

// Замена: описание не использует описание базового класса
std::string LuxuryRoom::GetDescription() const
{
    std::string status;
    if (m_status == "Свободен")
    {
        status = " Свободен";
    }
    else
    {
        status = " Занят";
    }
    return "Люксовый номер:" + std::to_string(GetNumber()) + status;
}

std::unique_ptr<BaseRoom> LuxuryRoom::Clone() const
{
    return std::make_unique<LuxuryRoom>(*this); // Копирование всех полей
}

