#pragma once

#include <stdexcept>
#include <string>
#include <string_view>

// Собственные исключения предметной области «Мини-гостиница».

// Два семейства:
//   std::runtime_error - ошибки времени работы: возникают при обычном ходе программы
//   (номер занят, номера нет в отеле и т.п.);
//   std::logic_error   - нарушения, которых в правильной программе быть не должно
//   (пустое имя гостя, цена <= 0 и т.п.).

// Ловить исключения нужно по const&, от частного типа к общему (до std::exception).

// ======================= Ошибки времени работы =======================


// Номер уже занят другим гостем (правило непересечения заселений)
class RoomOccupied : public std::runtime_error {
public:
    // запрещает неявное превращение числа в сумму
    explicit RoomOccupied(int roomNumber)
        : std::runtime_error("номер уже занят: " + std::to_string(roomNumber)) 
    {}
};

// Номер не готов к заселению: статус не «Свободен» (например, «Требуется уборка»)
class RoomNotReady : public std::runtime_error
{
public:
    RoomNotReady(int roomNumber, const std::string& status)
        : std::runtime_error{ "номер " + std::to_string(roomNumber)
                              + " не готов к заселению (статус: " + status + ")" }
    {}
};

// Выселение из пустого номера
class RoomEmpty : public std::runtime_error
{
public:
    explicit RoomEmpty(int roomNumber)
        : std::runtime_error{ "в номере " + std::to_string(roomNumber)
                              + " никто не живёт, выселять некого" }
    {}
};

// Нарушен минимальный срок проживания (у каждой категории номеров он свой)
class MinStayViolation : public std::runtime_error
{
public:
    MinStayViolation(int roomNumber, int minNights, int nights)
        : std::runtime_error{ "номер " + std::to_string(roomNumber) + ": минимальный срок проживания "
                              + std::to_string(minNights) + " ноч., запрошено "
                              + std::to_string(nights) }
    {}
};

// Номер с таким числом уже есть в отеле
class DuplicateRoom : public std::runtime_error
{
public:
    explicit DuplicateRoom(int roomNumber)
        : std::runtime_error{ "номер " + std::to_string(roomNumber) + " уже есть в фонде отеля" }
    {}
};

// Номера с таким числом нет в отеле
class RoomNotFound : public std::runtime_error
{
public:
    explicit RoomNotFound(int roomNumber)
        : std::runtime_error{ "номер " + std::to_string(roomNumber) + " не найден в отеле" }
    {}
};

// Гость уже заказывал эту услугу
class DuplicateService : public std::runtime_error
{
public:
    DuplicateService(const std::string& guestName, const std::string& serviceName)
        : std::runtime_error{ "услуга \"" + serviceName + "\" уже запрошена гостем " + guestName }
    {}
};

// У гостя нет такой услуги (нечего отменять)
class ServiceNotFound : public std::runtime_error
{
public:
    ServiceNotFound(const std::string& guestName, const std::string& serviceName)
        : std::runtime_error{ "услуга \"" + serviceName + "\" не найдена в списке гостя " + guestName }
    {}
};

// Услуги нет в прайс-листе отеля: цену посчитать нельзя
class UnknownService : public std::runtime_error
{
public:
    explicit UnknownService(std::string_view serviceName)
        : std::runtime_error{ "неизвестная услуга: " + std::string(serviceName) }
    {}
};

// ======================= Логические ошибки =======================

// Некорректные данные номера: номер <= 0 или цена <= 0
class InvalidRoomData : public std::logic_error
{
public:
    InvalidRoomData(int roomNumber, double price)
        : std::logic_error{ "некорректные данные номера: номер=" + std::to_string(roomNumber)
                            + ", цена=" + std::to_string(price) }
    {}
};

// Некорректные данные гостя: пустое имя или паспорт
class InvalidGuestData : public std::logic_error
{
public:
    InvalidGuestData(const std::string& name, const std::string& passport)
        : std::logic_error{ "некорректные данные гостя: имя='" + name
                            + "', паспорт='" + passport + "'" }
    {}
};

// Пустое название отеля
class InvalidHotelData : public std::logic_error
{
public:
    InvalidHotelData()
        : std::logic_error{ "название отеля не может быть пустым" }
    {}
};

// Пустое название услуги
class InvalidServiceName : public std::logic_error
{
public:
    InvalidServiceName()
        : std::logic_error{ "название услуги не может быть пустым" }
    {}
};

// Некорректное бронирование: пустое имя, номер <= 0, цена <= 0, нет правила отмены
class InvalidBookingData : public std::logic_error
{
public:
    explicit InvalidBookingData(const std::string& reason)
        : std::logic_error{ "некорректное бронирование: " + reason }
    {}
};


// ======================= ЛР6 =======================

// В заселении нет конкретного номера, а свободных номеров не осталось.
// Бросает Hotel::CheckInGuestToRoom(guest) - версия перегрузки без числа-номера.
// Это нарушение правила, а не результат поиска: гость пришёл, а селить некуда
// (в отличие от Hotel::PrintAvailableRooms, где «свободных нет» - обычный ответ)
class NoAvailableRoom : public std::runtime_error
{
public:
    explicit NoAvailableRoom(const std::string& hotelName)
        : std::runtime_error{ "в отеле \"" + hotelName + "\" нет свободных номеров" }
    {}
};

// Некорректная денежная сумма: отрицательные рубли или копейки вне 0..99.
// Бросает конструктор Rubles(рубли, копейки). Это логическая ошибка:
// в правильной программе такую сумму составить не должны
class InvalidMoneyData : public std::logic_error
{
public:
    InvalidMoneyData(long long rubles, int kopecks)
        : std::logic_error{ "некорректная сумма: рубли=" + std::to_string(rubles)
            + ", копейки=" + std::to_string(kopecks) }
    {}
};
