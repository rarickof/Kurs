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

    // ЛР6: общая часть обеих версий CancelService. Убирает услугу с позиции index: сдвигает
    // следующие элементы влево, уменьшает счётчик и очищает последнюю ячейку.
    // Индекс не проверяет - это делают вызывающие методы
    void RemoveServiceAt(int index);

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

    /*===== ЛР6: перегрузка методов =====*/
    // Два метода CancelService с одним именем и разными параметрами. Компилятор выбирает версию
    // при сборке по типу аргумента: CancelService("Завтрак") - версия 1 (строка),
    // CancelService(0) - версия 2 (число). Это перегрузка, а не переопределение (override из ЛР 5):
    // там версию выбирает программа во время работы по настоящему типу объекта.

    // Версия 1: отмена услуги по названию. Удаляет услугу из списка, сдвигая остальные влево.
    // Бросает ServiceNotFound, если такой услуги у гостя нет
    void CancelService(const std::string& serviceName);

    // Версия 2: отмена услуги по позиции в списке (позицию можно узнать через GetService).
    // Бросает std::out_of_range при неверном индексе
    void CancelService(int index);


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