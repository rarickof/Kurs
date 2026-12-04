#pragma once

#include "BaseRoom.hpp"
#include "IIncludedServices.hpp"

#include <memory>
#include <string>
#include <string_view>

// Гостиница: владеет номерами и формирует счёт гостя.
class Hotel {
private:
    std::string m_name;                                     // Название отеля
    std::unique_ptr<std::unique_ptr<BaseRoom>[]> m_rooms;   // Массив номеров (отель ими владеет)
    int m_roomsCount;                                       // Сколько номеров сейчас в массиве
    int m_roomsCapacity;                                    // На сколько элементов выделена память

    // Ищет номер по числу; возвращает nullptr, если такого номера нет (обычный результат поиска)
    [[nodiscard]] BaseRoom* FindRoomOrNull(int roomNumber) const;

    // Есть ли в отеле номер с таким числом
    [[nodiscard]] bool RoomExists(int roomNumber) const;

    // Возвращает номер по числу. Бросает RoomNotFound, если такого номера нет
    [[nodiscard]] BaseRoom& FindRoom(int roomNumber);

    // Увеличивает ёмкость массива номеров в 2 раза
    void ResizeArray();

public:
    // Создаёт отель "Без названия" без номеров
    Hotel();

    // Создаёт отель с названием. Бросает InvalidHotelData, если название пустое
    explicit Hotel(const std::string& name);

    // Правило пяти. Копирование глубокое (каждый номер клонируется через Clone()).
    Hotel(const Hotel& other);
    // Оператор присваивания a = b
    Hotel& operator=(const Hotel& other);

    /*=============Содержательные методы================*/

    // Добавляет номер в отель; владение переходит к отелю (std::move).
    // Бросает std::invalid_argument (пустой указатель) и DuplicateRoom (номер уже есть)
    void AddRoom(std::unique_ptr<BaseRoom> room);

    // Печатает описание всех свободных номеров
    void PrintAvailableRooms() const;

    /*===== ЛР6 перегрузка методов =====*/

   // Версия 1: заселение в номер с заданным числом.
   // Бросает RoomNotFound, а также исключения BaseRoom::CheckIn (RoomOccupied, RoomNotReady):
   // исключение пролетает сквозь Hotel к вызывающему коду
    void CheckInGuestToRoom(std::shared_ptr<Guest> guest, int roomNumber);

    // Версия 2: номер не задан - гость заселяется в первый свободный.
    // Бросает NoAvailableRoom, если свободных номеров нет
    void CheckInGuestToRoom(std::shared_ptr<Guest> guest);

    // Выселяет гостя из номера по числу. Бросает RoomNotFound и RoomEmpty
    void CheckOutFromRoom(int roomNumber);


    // Возвращает номер по числу только для чтения (например, чтобы напечатать его состояние).
    // Бросает RoomNotFound
    [[nodiscard]] const BaseRoom& GetRoom(int roomNumber) const;

    // Базовая цена услуги по прайс-листу отеля.
    // Бросает UnknownService, если услуги нет в прайс-листе
    [[nodiscard]] static double BaseServicePrice(std::string_view serviceName);

    // Цена услуги для тарифа, заданного интерфейсом: 0, если услуга включена
    // в тариф, иначе цена по прайс-листу. Метод не знает, какой именно класс номера стоит
    // за интерфейсом: заработает и с любой новой категорией, реализующей IIncludedServices
    [[nodiscard]] static double PriceUnderTariff(const IIncludedServices& tariff, std::string_view serviceName);

    // Цена одной услуги для конкретного номера. BaseRoom интерфейса не знает,
    // поэтому dynamic_cast во время работы выясняет, умеет ли этот номер включать услуги
    // в тариф: Стандарт и Люкс - да, Эконом - нет (получение nullptr и плата по прайсу)
    [[nodiscard]] double ServicePriceFor(const BaseRoom& room, std::string_view serviceName) const;

    // ЛР6: перегруженный расчёт счёта.
  
    // Версия 1: номер передан объектом.
    // Полная стоимость проживания гостя в номере на nights ночей с учётом заказанных услуг.
    // Бросает MinStayViolation (срок меньше минимального) и UnknownService
    [[nodiscard]] double FormBill(const Guest& guest, const BaseRoom& room, int nights) const;

    // Версия 2: администратору известно только число-номер комнаты.
    // Находит номер в отеле и вызывает версию 1. Бросает RoomNotFound, если номера нет
    [[nodiscard]] double FormBill(const Guest& guest, int roomNumber, int nights) const;

  
    // Печатает счёт: проживание, каждую услугу с ценой для этого номера и итог
    void PrintBill(const Guest& guest, const BaseRoom& room, int nights) const;


    // ЛР6: сколько номеров свободно для заселения (обычный результат проверки, не ошибка).
    // Вместе с GetRoomCount() даёт данные для шаблонной функции Percent (HotelMath.hpp):
    // доля занятых номеров - Percent(GetRoomCount() - CountAvailable(), GetRoomCount())
    [[nodiscard]] int CountAvailable() const;


    /*=============Геттеры================*/

    // Название отеля
    [[nodiscard]] std::string GetName() const;

    // Количество номеров в отеле
    [[nodiscard]] int GetRoomCount() const;
};