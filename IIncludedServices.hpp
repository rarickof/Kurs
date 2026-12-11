#pragma once

#include <string_view>

// Интерфейс-контракт: «номер включает часть услуг в стоимость проживания».
// интерфейс реализуют только StandardRoom и LuxuryRoom.
class IIncludedServices
{
public:
    // Виртуальный деструктор: удаление объекта через указатель на интерфейс безопасно.
    // noexcept - обещание, что деструктор не бросает исключений
    virtual ~IIncludedServices() noexcept = default;

    // Входит ли услуга в стоимость проживания (тогда за неё платить не нужно)
    [[nodiscard]] virtual bool IncludesService(std::string_view serviceName) const = 0;
};
