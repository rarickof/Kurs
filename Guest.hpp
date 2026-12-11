#pragma once

#include <string>
#include <vector>
#include <span>

// Гость гостиницы: имя, паспорт и список заказанных дополнительных услуг.
class Guest {
private:
    std::string m_name;
    std::string m_passport;

    // ЛР7: std::vector вместо ручного динамического массива.
    // Услуги добавляются в конец, их число растёт — vector делает это за O(1)
    // амортизированно и сам управляет памятью. Поля m_servicesCount, m_servicesCapacity
    // и метод ResizeArray больше не нужны: size() и push_back() их заменяют.
    std::vector<std::string> m_requestedServices;

    // Проверяет данные гостя. Бросает InvalidGuestData, если имя или паспорт пустые
    static void ValidateData(const std::string& name, const std::string& passport);

public:
    // Создаёт гостя "Неизвестный" с пустым списком услуг
    Guest();
    // Бросает InvalidGuestData вместо создания гостя "по умолчанию"
    Guest(const std::string& name, const std::string& passport);

    // ЛР7: правило нуля вместо правила пяти (ЛР 6).
    // Раньше был ручной конструктор копирования и operator=, потому что unique_ptr<string[]>
    // не копируется. Теперь vector<string> копируется глубоко сам, поэтому ни одна из пяти
    // специальных операций не пишется: компилятор создаёт правильные версии.

    void PrintInfo() const;

    // Бросает InvalidServiceName (пустое название) и DuplicateService (услуга уже заказана)
    void RequestService(const std::string& serviceName);

    /*===== ЛР6: перегрузка методов =====*/
    // Версия 1: по названию. Бросает ServiceNotFound
    void CancelService(const std::string& serviceName);
    // Версия 2: по позиции. Бросает std::out_of_range
    void CancelService(int index);

    // Цепочка вызовов через возврат *this
    Guest& WithService(const std::string& service);

    // Отмена сразу нескольких услуг. Возвращает, сколько услуг убрано.
    // Демонстрирует идиому remove_if + erase: сам алгоритм ничего не удаляет
    int CancelServices(std::span<const std::string> serviceNames);

    /*=============Геттеры================*/
    [[nodiscard]] std::string GetName() const;
    [[nodiscard]] std::string GetPassport() const;
    [[nodiscard]] int GetServicesCount() const;
    // Бросает std::out_of_range при неверном индексе
    [[nodiscard]] std::string GetService(int index) const;

    // ЛР7: доступ ко всему списку только для чтения — для алгоритмов и представлений (п. 2)
    [[nodiscard]] const std::vector<std::string>& GetServices() const;
};

