#include "Hotel.hpp"

#include "DomainExceptions.hpp"

#include <iostream>
#include <stdexcept>

// Начальная ёмкость динамического массива.
const int INITIAL_CAPACITY = 5;

// Конструктор по умолчанию
Hotel::Hotel()
    : m_name("Без названия"),
    m_rooms(std::make_unique<std::unique_ptr<BaseRoom>[]>(INITIAL_CAPACITY)),
    m_roomsCount(0),
    m_roomsCapacity(INITIAL_CAPACITY) {}

// Конструктор с параметрами
Hotel::Hotel(const std::string& name)
    : m_name{ name }
    , m_rooms{ std::make_unique<std::unique_ptr<BaseRoom>[]>(INITIAL_CAPACITY) }
    , m_roomsCount{ 0 }
    , m_roomsCapacity{ INITIAL_CAPACITY }
{
    // Правило: название не может быть пустым
    if (name.empty())
    {
        throw InvalidHotelData{};
    }
}

// Копирующий конструктор (глубокое копирование)
Hotel::Hotel(const Hotel& other)
    : m_name{ other.m_name }
    , m_rooms{ std::make_unique<std::unique_ptr<BaseRoom>[]>(other.m_roomsCapacity) }
    , m_roomsCount{ other.m_roomsCount }
    , m_roomsCapacity{ other.m_roomsCapacity }
{
    for (int i = 0; i < m_roomsCount; ++i)
    {
        m_rooms[i] = other.m_rooms[i]->Clone();
    }
}

// Оператор присваивания a = b
Hotel& Hotel::operator=(const Hotel& other)
{
    // Защита от самоприсваивания
    if (this == &other)
    {
        return *this;
    }

    // Копии номеров готовятся в новом массиве до изменения this:
    // если Clone() бросит исключение, отель останется прежним (строгая гарантия)
    auto newRooms = std::make_unique<std::unique_ptr<BaseRoom>[]>(other.m_roomsCapacity);
    for (int i = 0; i < other.m_roomsCount; ++i)
    {
        newRooms[i] = other.m_rooms[i]->Clone();
    }

    m_name = other.m_name;
    m_rooms = std::move(newRooms);
    m_roomsCount = other.m_roomsCount;
    m_roomsCapacity = other.m_roomsCapacity;

    return *this;
}

// Увеличение ёмкости массива
void Hotel::ResizeArray()
{
    const int newCapacity = m_roomsCapacity * 2;
    auto newArray = std::make_unique<std::unique_ptr<BaseRoom>[]>(newCapacity);

    // Исправлено: номера не клонируются, а перекладываются (перемещение unique_ptr не бросает)
    for (int i = 0; i < m_roomsCount; ++i)
    {
        newArray[i] = std::move(m_rooms[i]);
    }

    m_rooms = std::move(newArray);
    m_roomsCapacity = newCapacity;
}

// Вспомогательный метод: поиск номера, nullptr если не найден
BaseRoom* Hotel::FindRoomOrNull(int roomNumber) const
{
    for (int i = 0; i < m_roomsCount; ++i)
    {
        if (m_rooms[i]->GetNumber() == roomNumber)
        {
            return m_rooms[i].get();//.get() возращает указатель на адрес объекта
        }
    }
    return nullptr;
}

// Вспомогательный метод: есть ли номер с таким числом
bool Hotel::RoomExists(int roomNumber) const
{
    return FindRoomOrNull(roomNumber) != nullptr;
}

// Вспомогательный метод: поиск номера или исключение
BaseRoom& Hotel::FindRoom(int roomNumber)
{
    if (BaseRoom* room = FindRoomOrNull(roomNumber))
    {
        return *room;
    }
    throw RoomNotFound{ roomNumber };
}

/*===============================================================================================*/

/// Добавление номера
void Hotel::AddRoom(std::unique_ptr<BaseRoom> room)
{
    // Все проверки - до изменения отеля (строгая гарантия)
    if (!room)
    {
        throw std::invalid_argument(" Нельзя добавить в отель пустой номер");
    }

    const int roomNumber = room->GetNumber();

    if (RoomExists(roomNumber))
    {
        throw DuplicateRoom{ roomNumber };
    }

    // Если массив заполнен - расширение
    if (m_roomsCount >= m_roomsCapacity)
    {
        ResizeArray();
    }

    m_rooms[m_roomsCount] = std::move(room);
    ++m_roomsCount;
    std::cout << " Номер " << roomNumber << " добавлен в отель \"" << m_name << "\".\n";
}

// Печать свободных номеров
void Hotel::PrintAvailableRooms() const
{
    std::cout << "=== Свободные номера в отеле \"" << m_name << "\" ===\n";
    bool found = false;

    for (int i = 0; i < m_roomsCount; ++i)
    {
        if (m_rooms[i]->IsAvailable())
        {
            std::cout << "  " << m_rooms[i]->GetDescription() << "\n";
            found = true;
        }
    }

    // "Свободных нет" - обычный результат, а не ошибка, поэтому исключения здесь нет
    if (!found)
    {
        std::cout << "Свободных номеров нет.\n";
    }
    std::cout << "=========================================\n";
}

// ЛР6 версия 1 перегрузки: заселение в номер с заданным числом
void Hotel::CheckInGuestToRoom(std::shared_ptr<Guest> guest, int roomNumber)
{
    // Если номера нет - FindRoom бросит RoomNotFound; исключения CheckIn летят дальше
    FindRoom(roomNumber).CheckIn(guest);
}


// ЛР6 версия 2 перегрузки: номер не задан - берётся первый свободный
void Hotel::CheckInGuestToRoom(std::shared_ptr<Guest> guest)
{
    for (int i = 0; i < m_roomsCount; ++i)
    {
        if (m_rooms[i]->IsAvailable())
        {
            m_rooms[i]->CheckIn(guest);   // исключения CheckIn летят дальше к вызывающему коду
            return;
        }
    }
    // Заселить некуда: гость пришёл, а места нет - нарушение правила, а не обычный результат
    // поиска (в отличие от PrintAvailableRooms, где «свободных нет» - обычный ответ)
    throw NoAvailableRoom{ m_name };
}

// Выселение гостя
void Hotel::CheckOutFromRoom(int roomNumber)
{
    FindRoom(roomNumber).CheckOut();
}

// Доступ к номеру только для чтения
const BaseRoom& Hotel::GetRoom(int roomNumber) const
{
    if (const BaseRoom* room = FindRoomOrNull(roomNumber))
    {
        return *room;
    }
    throw RoomNotFound{ roomNumber };
}
/*===============================================================================================*/

double Hotel::BaseServicePrice(std::string_view serviceName) {
    struct Entry 
    { 
        std::string_view name; 
        double price; 
    };

    // массив инициализируется один раз, его нельзя изменить
    static constexpr Entry catalog[] = 
    {
        {"Завтрак", 300.0}, 
        {"Парковка", 200.0},
        {"Прачечная", 500.0}, 
        {"Такси", 700.0}
    };

    // перебор всех элементов catalog
    for (const auto& services : catalog) 
    {
        if (services.name == serviceName) // совпадение запрошенной услуги с записью каталога
        {
            return services.price; //Возврат цены
        }
    }
    // Если услуга не найдена, создаётся исключение (throw).
    throw UnknownService{ serviceName };
}

// Работа через интерфейс: класс номера неизвестен, известен только контракт
double Hotel::PriceUnderTariff(const IIncludedServices& tariff, std::string_view serviceName)
{
    if (tariff.IncludesService(serviceName))
    {
        return 0.0; // услуга входит в тариф - платить не нужно
    }
    return BaseServicePrice(serviceName); // иначе цена по прайс-листу
}

// Проверка типа во время выполнения
double Hotel::ServicePriceFor(const BaseRoom& room, std::string_view serviceName) const
{
    // dynamic_cast - безопасное приведение типов во время работы программы. Он проверяет по
    // настоящему типу объекта, реализует ли номер интерфейс IIncludedServices.
    if (const auto* tariff = dynamic_cast<const IIncludedServices*>(&room))
    {
        return PriceUnderTariff(*tariff, serviceName);
    }
    return BaseServicePrice(serviceName); // тарифа с услугами нет - цена отеля по прайс-листу
}

// ЛР6 версия 1 перегрузки: полная стоимость проживания с услугами, номер передан объектом
double Hotel::FormBill(const Guest& guest, const BaseRoom& room, int nights) const
{
    // Стоимость проживания зависит от категории номера (виртуальный метод, позднее связывание)
    double sum = room.CalculateCost(nights);
    for (int i = 0; i < guest.GetServicesCount(); ++i)
    {
        sum += ServicePriceFor(room, guest.GetService(i));
    }
    return sum;
}


// ЛР6 версия 2 перегрузки: номер задан числом. Находит номер и передаёт работу версии 1
// (правило расчёта записано в одном месте). Вызов FormBill(guest, 201, 4) выбирает эту версию,
// потому что 201 - это int, а FormBill(guest, room, 4) - версию 1: по типу второго аргумента
double Hotel::FormBill(const Guest& guest, int roomNumber, int nights) const
{
    return FormBill(guest, GetRoom(roomNumber), nights);   // GetRoom бросит RoomNotFound
}

// Печать счёта
void Hotel::PrintBill(const Guest& guest, const BaseRoom& room, int nights) const
{
    // Итог считается до любого вывода: если счёт сформировать нельзя
    // (MinStayViolation, UnknownService), исключение вылетает раньше печати, и на экране
    // не остаётся наполовину напечатанного счёта
    const double total = FormBill(guest, room, nights);

    std::cout << "--- Счёт: номер " << room.GetNumber() << ", " << nights << " ноч. ---\n";
    std::cout << "  Проживание: " << room.CalculateCost(nights) << "\n";
    for (int i = 0; i < guest.GetServicesCount(); ++i)
    {
        const std::string service = guest.GetService(i);
        std::cout << "  " << service << ": " << ServicePriceFor(room, service) << "\n";
    }
    std::cout << "  Итого: " << total << "\n";
}

// ЛР6: сколько номеров свободно. Считает номера, для которых IsAvailable() истинно
int Hotel::CountAvailable() const
{
    int count = 0;
    for (int i = 0; i < m_roomsCount; ++i)
    {
        if (m_rooms[i]->IsAvailable())
        {
            ++count;
        }
    }
    return count;
}

/*=============Геттеры================*/

std::string Hotel::GetName() const
{
    return m_name;
}

int Hotel::GetRoomCount() const
{
    return m_roomsCount;
}
