#pragma once

#include <string>
#include <memory>

//Гость
class Guest {
private:
    std::string m_name;                                 // Имя гостя
    std::string m_passport;                             // Паспорт гостя
    std::unique_ptr<std::string[]> m_requestedServices; // Названия заказанных услуг
    int m_servicesCount;                                // Сколько услуг сейчас в массиве
    int m_servicesCapacity;                              // На сколько элементов выделена память

    // Проверяет данные гостя. Бросает InvalidGuestData, если имя или паспорт пустые
    static void ValidateData(const std::string& name, const std::string& passport);
    
    // Увеличивает ёмкость массива услуг в 2 раза
    void ResizeArray();

public:
    // Создаёт гостя "Неизвестный" с пустым списком услуг
    Guest();

    // Создаёт гостя с именем и паспортом.
    // Бросает InvalidGuestData вместо создания гостя "по умолчанию"
    Guest(const std::string& name, const std::string& passport);

    // Правило пяти. Копирование глубокое (копируется весь массив услуг).
    Guest(const Guest& other);

    // Оператор присваивания a = b: значения справа копируются в левую переменную
    Guest& operator=(const Guest& other);

    /*=============Содержательные методы================*/

    // Печатает имя, паспорт и список услуг гостя
    void PrintInfo() const;

    // Добавляет услугу в список гостя; при нехватке места расширяет массив.
    // Бросает InvalidServiceName (пустое название) и DuplicateService (услуга уже заказана).
    // Все проверки идут до изменения списка (строгая гарантия)
    void RequestService(const std::string& serviceName);

    // Удаляет услугу из списка, сдвигая остальные влево.
    // Бросает ServiceNotFound, если такой услуги у гостя нет
    void CancelService(const std::string& serviceName);

    // Добавляет услугу и возвращает самого гостя (this): можно писать цепочкой
    // guest.WithService("Завтрак").WithService("Парковка")
    Guest& WithService(const std::string& service);

    /*=============Геттеры================*/

    // Имя гостя
    [[nodiscard]] std::string GetName() const;

    // Паспорт гостя
    [[nodiscard]] std::string GetPassport() const;

    // Сколько услуг сейчас в списке
    [[nodiscard]] int GetServicesCount() const;

    // Название услуги по её позиции в списке.
    // Бросает std::out_of_range при неверном индексе
    [[nodiscard]] std::string GetService(int index) const;
};