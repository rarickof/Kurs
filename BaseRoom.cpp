#include "BaseRoom.hpp"

#include "DomainExceptions.hpp"

#include <stdexcept>
#include <iostream>

// Проверка правил предметной области для данных номера
void BaseRoom::ValidateRoomData(int number, double pricePerNight)
{
    if (number <= 0 || pricePerNight <= 0.0)
    {
        throw InvalidRoomData{ number, pricePerNight };
    }
}

// Конструктор с параметрами
BaseRoom::BaseRoom(int number, double pricePerNight)
    : m_number{ number }
    , m_pricePerNight{ pricePerNight }
{
    // Проверка правила предметной области. Если данные неверны, исключение прерывает
    // конструктор: счётчик не увеличивается, сообщение "создан" не печатается
    ValidateRoomData(number, pricePerNight);

    std::cout << "BaseRoom() создан: номер " << number << "\n";
    ++m_numOfRooms;
}

// Конструктор копирования
BaseRoom::BaseRoom(const BaseRoom& other)
    : m_number{ other.m_number }
    , m_pricePerNight{ other.m_pricePerNight }
    , m_currentGuest{ other.m_currentGuest }
    , m_status{ other.m_status }
{
    ++m_numOfRooms;
}

// Оператор присваивания a = b: поэлементно копирует поля
BaseRoom& BaseRoom::operator=(const BaseRoom& other)
{
    if (this == &other)
    {
        return *this;
    }

    m_number = other.m_number;
    m_pricePerNight = other.m_pricePerNight;
    m_status = other.m_status;
    m_currentGuest = other.m_currentGuest;

    return *this; // возврат самого объекта: a = b = c
}

// Виртуальный метод с реализацией: наследник может переопределить (позднее связывание)
std::string BaseRoom::GetDescription() const
{
    return "Номер " + std::to_string(m_number) +
        ", цена: " + std::to_string(m_pricePerNight) +
        ", статус:" + m_status;
}

// Заселение гостя
void BaseRoom::CheckIn(std::shared_ptr<Guest> guest)
{
    // Нарушения правил теперь создают исключения (throw)
    if (!guest)
    {
        throw std::invalid_argument("попытка заселить несуществующего гостя в номер "
            + std::to_string(m_number));
    }
    if (!m_currentGuest.expired())
    {
        throw RoomOccupied{ m_number }; // правило непересечения
    }
    if (m_status != "Свободен")
    {
        throw RoomNotReady{ m_number, m_status }; // правило готовности номера
    }

    // Строгая гарантия: все проверки выполнены до изменения состояния
    m_currentGuest = guest; // Агрегация: сохранение слабой ссылки на гостя
    m_status = "Занят";     // Смена состояния
    std::cout << " Гость " << guest->GetName() << " заселён в номер " << m_number << ".\n";
}

// Выселение гостя
void BaseRoom::CheckOut()
{
    auto lockedGuest = m_currentGuest.lock();
    if (!lockedGuest)
    {
        throw RoomEmpty{ m_number }; // выселять некого
    }

    // Имя сохраняется в локальную переменную до обрыва связи с гостем
    const std::string guestName = lockedGuest->GetName();
    m_currentGuest.reset();

    // Жизненный цикл: после выезда номер переходит в состояние "Требуется уборка"
    m_status = "Требуется уборка";
    std::cout << " Гость " << guestName << " выехал из номера " << m_number << ".\n";
}

// Уборка номера: после неё номер снова готов к заселению
void BaseRoom::MarkCleaned()
{
    // Убирать номер с живущим гостем нельзя - правило непересечения заселений
    if (!m_currentGuest.expired())
    {
        throw RoomOccupied{ m_number };
    }

    m_status = "Свободен";   // Жизненный цикл: уборка завершает состояние "Требуется уборка"
    std::cout << " Номер " << m_number << " убран, статус: Свободен.\n";
}

// Вывод информации о номере
void BaseRoom::PrintInfo() const
{
    std::cout << "  Номер: " << m_number
        << " | Цена: " << m_pricePerNight << " руб./ночь"
        << " | Статус: " << m_status;

    if (auto lockedGuest = m_currentGuest.lock())
    {
        std::cout << " | Гость: " << lockedGuest->GetName();
    }
    std::cout << std::endl;
}

// Проверка доступности: номер свободен и в нём нет жильца
bool BaseRoom::IsAvailable() const
{
    return (m_status == "Свободен" && m_currentGuest.expired());
}

// Смена номера комнаты
int BaseRoom::SetNumber(int number)
{
    ValidateRoomData(number, m_pricePerNight);
    return m_number = number;
}


// лр6 сравнение номеров по числу-номеру комнаты
bool BaseRoom::operator==(const BaseRoom& other) const
{
    return m_number == other.m_number;
}

// <=> написан вручную, а не = default: defaulted-версия сравнивала бы все поля подряд,
// включая std::weak_ptr<Guest> и статус, а weak_ptr не сравнивается.
// Порядок и равенство идут по одному и тому же полю, поэтому согласованы
std::strong_ordering BaseRoom::operator<=>(const BaseRoom& other) const
{
    return m_number <=> other.m_number;
}

// лр6 вывод номера в поток через ссылку на базовый класс
std::ostream& operator<<(std::ostream& out, const BaseRoom& room)
{
    return out << room.GetDescription();   // позднее связывание внутри: версия настоящего типа
}

/*=============Геттеры================*/

int BaseRoom::GetNumber() const
{
    return m_number;
}

double BaseRoom::GetPricePerNight() const
{
    return m_pricePerNight;
}

std::string BaseRoom::GetStatus() const
{
    return m_status;
}

int BaseRoom::GetUsedRooms()
{
    return m_numOfRooms;
}