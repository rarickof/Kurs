#include "Guest.hpp"

#include "DomainExceptions.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <ranges>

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
    : m_name{ "Неизвестный" }
    , m_passport{ "0000 000000" }
{}

// Конструктор с параметрами
Guest::Guest(const std::string& name, const std::string& passport)
    : m_name{ name }
    , m_passport{ passport }
{
    // Если данные неверны - исключение, объект не создаётся
    ValidateData(name, passport);
}

// Печать информации о госте
void Guest::PrintInfo() const
{
    std::cout << "=== Информация о госте ===\n";
    std::cout << "  ФИО:      " << m_name << "\n";
    std::cout << "  Паспорт:  " << m_passport << "\n";
    std::cout << "  Услуги:  ";
    if (m_requestedServices.empty())
    {
        std::cout << "нет";
    }
    else
    {
        // Обход с разделителями — алгоритма «печать через запятую» в списке нет
        bool first = true;
        for (const std::string& service : m_requestedServices)
        {
            if (!first)
            {
                std::cout << ", ";
            }
            std::cout << service;
            first = false;
        }
    }
    std::cout << "\n==========================\n";
}

// Запрос услуги
void Guest::RequestService(const std::string& serviceName)
{
    if (serviceName.empty())
    {
        throw InvalidServiceName{};
    }
    // ЛР7: поиск дубликата — std::ranges::find вместо ручного цикла
    if (std::ranges::find(m_requestedServices, serviceName) != m_requestedServices.end())
    {
        throw DuplicateService{ m_name, serviceName };
    }
    // Все проверки прошли — только теперь меняем состояние (строгая гарантия).
    // push_back сам расширит память при нехватке места
    m_requestedServices.push_back(serviceName);
    std::cout << "  Гость " << m_name << " запросил услугу \"" << serviceName << "\".\n";
}

// ЛР6 версия 1 перегрузки: отмена услуги по названию
void Guest::CancelService(const std::string& serviceName)
{
    const auto found = std::ranges::find(m_requestedServices, serviceName);
    if (found == m_requestedServices.end())
    {
        throw ServiceNotFound{ m_name, serviceName };
    }
    // erase сам сдвигает хвост влево и уменьшает size() — ручной сдвиг не нужен
    m_requestedServices.erase(found);
    std::cout << " Гость " << m_name << " отменил услугу \"" << serviceName << "\".\n";
}

// ЛР6 версия 2 перегрузки: отмена услуги по позиции в списке
void Guest::CancelService(int index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= m_requestedServices.size())
    {
        throw std::out_of_range("индекс услуги вне диапазона: " + std::to_string(index));
    }
    const std::string serviceName = m_requestedServices[static_cast<std::size_t>(index)];
    m_requestedServices.erase(m_requestedServices.begin() + index);
    std::cout << " Гость " << m_name << " отменил услугу \"" << serviceName
        << "\" (позиция " << index << ").\n";
}

int Guest::CancelServices(std::span<const std::string> serviceNames)
{
    // Сколько услуг было — понадобится, чтобы посчитать, сколько убрали
    const std::size_t sizeBefore = m_requestedServices.size();

    // remove_if НЕ удаляет элементы: он переставляет «оставшиеся» в начало
    // и возвращает границу хвоста. Удаляет хвост метод erase контейнера.
    // Если забыть erase, размер вектора не изменится, а в хвосте останутся
    // элементы в неопределённом состоянии
    const auto removed = std::ranges::remove_if(m_requestedServices,
        [serviceNames](const std::string& service)
        {
            return std::ranges::find(serviceNames, service) != serviceNames.end();
        });
    m_requestedServices.erase(removed.begin(), removed.end());

    // Количество удалённых — разность размеров: std::distance в памятке нет
    const int count = static_cast<int>(sizeBefore - m_requestedServices.size());
    if (count > 0)
    {
        std::cout << " Гость " << m_name << " отменил услуг: " << count << ".\n";
    }
    return count;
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
    return static_cast<int>(m_requestedServices.size());
}

std::string Guest::GetService(int index) const
{
    if (index < 0 || static_cast<std::size_t>(index) >= m_requestedServices.size())
    {
        throw std::out_of_range("индекс услуги вне диапазона: " + std::to_string(index));
    }
    return m_requestedServices[static_cast<std::size_t>(index)];
}

const std::vector<std::string>& Guest::GetServices() const
{
    return m_requestedServices;
}

