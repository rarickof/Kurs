#include "Booking.hpp"

#include "DomainExceptions.hpp"

#include <iostream>

Booking::Booking(std::string_view guestName, int roomNumber, double nightPrice,
    std::unique_ptr<ICancellationPolicy> policy)
    : m_guestName{ guestName }
    , m_roomNumber{ roomNumber }
    , m_nightPrice{ nightPrice }
    , m_policy{ std::move(policy) }
{
    // Нарушение правила - исключение. Объект не создаётся,
    // поэтому "полуготовых" бронирований без правила отмены не бывает
    if (m_guestName.empty())
    {
        throw InvalidBookingData{ "имя гостя не может быть пустым" };
    }
    if (m_roomNumber <= 0)
    {
        throw InvalidBookingData{ "номер комнаты должен быть > 0" };
    }
    if (m_nightPrice <= 0.0)
    {
        throw InvalidBookingData{ "цена ночи должна быть > 0" };
    }
    if (!m_policy)
    {
        throw InvalidBookingData{ "не задано правило отмены" };
    }

    std::cout << "Booking() создано: гость " << m_guestName << ", номер " << m_roomNumber << "\n";
}

// Принимает новую политику, старую - заменяет
void Booking::SetPolicy(std::unique_ptr<ICancellationPolicy> policy)
{
    // Проверка до изменения: при ошибке бронирование остаётся с прежним правилом
    if (!policy)
    {
        throw InvalidBookingData{ "не задано правило отмены" };
    }
    m_policy = std::move(policy); // старое правило уничтожается автоматически
}

// Бронирование само штраф не считает: поручает расчёт объекту поведения (m_policy)
double Booking::CancellationPenalty(int hoursBeforeArrival) const
{
    if (hoursBeforeArrival < 0)
    {
        throw InvalidBookingData{ "отмена возможна только до заезда" };
    }
    return m_policy->PenaltyFor(hoursBeforeArrival, m_nightPrice);
}

/*=============Геттеры================*/

std::string Booking::GetGuestName() const
{
    return m_guestName;
}

int Booking::GetRoomNumber() const
{
    return m_roomNumber;
}

double Booking::GetNightPrice() const
{
    return m_nightPrice;
}
