#pragma once

#include "ICancellationPolicy.hpp"

#include <string>
#include <string_view>
#include <memory>


class Booking {
private:
    std::string m_guestName;                       // Имя гостя
    int m_roomNumber;                              // Номер забронированной комнаты
    double m_nightPrice;                           // Стоимость одной ночи
    std::unique_ptr<ICancellationPolicy> m_policy; // Объект поведения: бронирование владеет своим правилом

public:
    // Создаёт бронирование с заданным правилом отмены (статическое конфигурирование).
    // Бросает InvalidBookingData: пустое имя, номер <= 0, цена <= 0 или пустое правило
    Booking(std::string_view guestName, int roomNumber, double nightPrice, std::unique_ptr<ICancellationPolicy> policy);

    // Заменяет правило отмены (динамическое конфигурирование).
    // Старое правило уничтожается автоматически. Бросает InvalidBookingData, если правило пустое
    void SetPolicy(std::unique_ptr<ICancellationPolicy> policy);

    // Считает штраф за отмену за hoursBeforeArrival часов до заезда;
    // расчёт поручается текущему объекту поведения.
    // Бросает InvalidBookingData, если отмена запрошена после заезда (часы < 0)
    [[nodiscard]] double CancellationPenalty(int hoursBeforeArrival) const;

    /*=============Геттеры================*/

    // Имя гостя брони
    [[nodiscard]] std::string GetGuestName() const;

    // Число-номер забронированной комнаты
    [[nodiscard]] int GetRoomNumber() const;

    // Цена одной ночи
    [[nodiscard]] double GetNightPrice() const;
};
