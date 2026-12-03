#include "Guest.hpp"

#include "DomainExceptions.hpp"

#include <stdexcept>
#include <iostream>

// Начальная ёмкость динамического массива.
const int INITIAL_CAPACITY = 5;

// Проверка правил предметной области для данных гостя
void Guest::ValidateData(const std::string& name, const std::string& passport)
{
    if (name.empty() || passport.empty())
    {
        throw InvalidGuestData{ name, passport };
    }
}

// Конструктор по умолчанию
Guest::Guest()
    : m_name("Неизвестный"),
    m_passport("0000 000000"),
    m_requestedServices(std::make_unique<std::string[]>(INITIAL_CAPACITY)),
    m_servicesCount(0),
    m_servicesCapacity(INITIAL_CAPACITY)
{}

// Конструктор с параметрами
Guest::Guest(const std::string& name, const std::string& passport)
    : m_name{ name }
    , m_passport{ passport }
    , m_requestedServices{ std::make_unique<std::string[]>(INITIAL_CAPACITY) }
    , m_servicesCount{ 0 }
    , m_servicesCapacity{ INITIAL_CAPACITY }
{
    // Если данные неверны - исключение, объект не создаётся
    ValidateData(name, passport);
}

// Увеличение ёмкости массива в 2 раза
void Guest::ResizeArray()
{
    const int newCapacity = m_servicesCapacity * 2;
    auto newArray = std::make_unique<std::string[]>(newCapacity);

    for (int i = 0; i < m_servicesCount; ++i)
    {
        newArray[i] = std::move(m_requestedServices[i]);
    }

    // Старый массив заменяется только в конце: если выделение памяти бросит исключение,
    // список услуг гостя останется прежним
    m_requestedServices = std::move(newArray);
    m_servicesCapacity = newCapacity;

    std::cout << " Массив услуг расширен до " << m_servicesCapacity << " элементов." << std::endl;
}

// Копирующий конструктор: глубокая копия массива услуг
Guest::Guest(const Guest& other)
    : m_name{ other.m_name }
    , m_passport{ other.m_passport }
    , m_requestedServices{ std::make_unique<std::string[]>(other.m_servicesCapacity) }
    , m_servicesCount{ other.m_servicesCount }
    , m_servicesCapacity{ other.m_servicesCapacity }
{
    for (int i = 0; i < m_servicesCount; ++i)
    {
        m_requestedServices[i] = other.m_requestedServices[i];
    }
}

// Оператор присваивания a = b: значения справа копируются в левую переменную.
// Без собственного оператора unique_ptr не скопировался бы, а поверхностное копирование
// двух владельцев одного массива привело бы к ошибке.
Guest& Guest::operator=(const Guest& other)
{
    if (this == &other)
    {
        return *this;
    }

    // Копия готовится ДО изменения this: если копирование бросит исключение,
    // гость останется прежним (строгая гарантия)
    auto newArray = std::make_unique<std::string[]>(other.m_servicesCapacity);
    for (int i = 0; i < other.m_servicesCount; ++i)
    {
        newArray[i] = other.m_requestedServices[i];
    }

    m_name = other.m_name;
    m_passport = other.m_passport;
    m_requestedServices = std::move(newArray);
    m_servicesCount = other.m_servicesCount;
    m_servicesCapacity = other.m_servicesCapacity;

    return *this;
}

// Печать информации о госте
void Guest::PrintInfo() const
{
    std::cout << "=== Информация о госте === " << std::endl;
    std::cout << "  ФИО:      " << m_name << std::endl;
    std::cout << "  Паспорт:  " << m_passport << std::endl;

    if (m_servicesCount == 0)
    {
        std::cout << "  Услуги:  нет" << std::endl;
    }
    else
    {
        std::cout << "  Услуги:  ";
        for (int i = 0; i < m_servicesCount; ++i)
        {
            std::cout << m_requestedServices[i];
            if (i < m_servicesCount - 1)
            {
                std::cout << ", ";
            }
        }
        std::cout << std::endl;
    }
    std::cout << "==========================" << std::endl;
}

// Запрос услуги
void Guest::RequestService(const std::string& serviceName)
{
    if (serviceName.empty())
    {
        throw InvalidServiceName{};
    }

    for (int i = 0; i < m_servicesCount; ++i)
    {
        if (m_requestedServices[i] == serviceName)
        {
            throw DuplicateService{ m_name, serviceName };
        }
    }

    // Если массив заполнен - расширение
    if (m_servicesCount >= m_servicesCapacity)
    {
        ResizeArray();
    }

    m_requestedServices[m_servicesCount] = serviceName;
    ++m_servicesCount;

    std::cout << "  Гость " << m_name << " запросил услугу \"" << serviceName << "\"." << std::endl;
}


// ЛР6: общая часть обеих версий CancelService (код записан в одном месте, а не дважды)
void Guest::RemoveServiceAt(int index)
{
    for (int i = index; i < m_servicesCount - 1; ++i)
    {
        m_requestedServices[i] = std::move(m_requestedServices[i + 1]);
    }
    --m_servicesCount;
    m_requestedServices[m_servicesCount] = "";
}

// ЛР6 версия 1 перегрузки: отмена услуги по названию
void Guest::CancelService(const std::string& serviceName)
{
    for (int i = 0; i < m_servicesCount; ++i)
    {
        if (m_requestedServices[i] == serviceName)
        {
            RemoveServiceAt(i);
            std::cout << " Гость " << m_name << " отменил услугу \"" << serviceName << "\".\n";
            return;
        }
    }
    throw ServiceNotFound{ m_name, serviceName };
}

// ЛР6 версия 2 перегрузки: отмена услуги по позиции в списке
void Guest::CancelService(int index)
{
    if (index < 0 || index >= m_servicesCount)
    {
        throw std::out_of_range("индекс услуги вне диапазона: " + std::to_string(index));
    }
    const std::string serviceName = m_requestedServices[index];   // имя запоминаем до удаления
    RemoveServiceAt(index);
    std::cout << " Гость " << m_name << " отменил услугу \"" << serviceName << "\" (позиция " << index << ").\n";
}

// Добавление услуги с возвратом *this для цепочки вызовов
Guest& Guest::WithService(const std::string& service)
{
    RequestService(service);
    return *this;
}

/*=============Геттеры================*/

std::string Guest::GetName() const
{
    return m_name;
}

std::string Guest::GetPassport() const
{
    return m_passport;
}

int Guest::GetServicesCount() const
{
    return m_servicesCount;
}

std::string Guest::GetService(int index) const
{
    if (index < 0 || index >= m_servicesCount)
    {
        throw std::out_of_range("индекс услуги вне диапазона: " + std::to_string(index));
    }
    return m_requestedServices[index];
}