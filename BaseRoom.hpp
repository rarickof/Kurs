#pragma once

#include "Guest.hpp"

#include <memory>
#include <string>
#include <compare>

// Родительский класс с наследниками: EconomyRoom, StandardRoom, LuxuryRoom
class BaseRoom {
private:
    int m_number;                    // Номер комнаты
    double m_pricePerNight;          // Стоимость за ночь

    std::weak_ptr<Guest> m_currentGuest; // Текущий жилец (агрегация: номер гостем не владеет)

    // Количество созданных номеров (inline static - инициализация прямо в классе)
    inline static int m_numOfRooms{ 0 };

    // Проверяет данные номера.
    // Бросает InvalidRoomData, если номер <= 0 или цена <= 0
    static void ValidateRoomData(int number, double pricePerNight);

protected:
    // "Свободен" | "Занят" | "Требуется уборка"
    std::string m_status{ "Свободен" };

public:
    // Создаёт номер. Бросает InvalidRoomData вместо создания "номера 0"
    // со значениями по умолчанию: объект с неверными данными не появляется вовсе
    BaseRoom(int number, double pricePerNight);

    //Конструктор копирования
    BaseRoom(const BaseRoom& other);

    // Оператор присваивания a = b
    BaseRoom& operator=(const BaseRoom& other);

    // Перемещающие операции не бросают исключений
    BaseRoom(BaseRoom&& other) noexcept = default;
    BaseRoom& operator=(BaseRoom&& other) noexcept = default;

    // Виртуальный деструктор: сначала очищается память наследника, затем базы.
    // noexcept - деструктор не бросает исключений
    virtual ~BaseRoom() noexcept = default;

    // Виртуальный метод с реализацией: текстовое описание номера.
    // Наследник может дополнить или заменить его (позднее связывание)
    [[nodiscard]] virtual std::string GetDescription() const;

    // Чистый виртуальный метод делает класс абстрактным(нельзя создать объект BaseRoom).
    // Стоимость проживания за nights ночей; у каждой категории своя формула.
    // Бросает MinStayViolation, если срок меньше минимального
    [[nodiscard]] virtual double CalculateCost(int nights) const = 0;

    // Производный класс должен вернуть указатель на копию самого себя (глубокое копирование)
    [[nodiscard]] virtual std::unique_ptr<BaseRoom> Clone() const = 0;

    // Невиртуальный метод - раннее связывание: версия выбирается при компиляции
    // по типу указателя или ссылки. Через BaseRoom& всегда вызовется эта версия,
    // даже если объект на самом деле EconomyRoom (который скрывает метод своей версией).
    [[nodiscard]] std::string GetKind() const
    {
        return " номер гостиницы";
    }


    /*===== лр6 зад. 2: операторы сравнения =====*/
    // Оба оператора сравнивают номера по одному и тому же полю - числу-номеру комнаты, поэтому
    // не противоречат друг другу: равные по == номера не могут быть «меньше» или «больше».
    // Сравнение идёт через ссылку на базовый класс и не зависит от категории:
    // Эконом №101 и Люкс №101 считаются одним и тем же номером (в одном отеле такого не бывает:
    // AddRoom бросит DuplicateRoom).

    // Два номера равны, если совпадает число-номер комнаты (сравнение по содержимому).
    // operator!= в C++20 выводится из operator== автоматически - писать его не нужно
    [[nodiscard]] bool operator==(const BaseRoom& other) const;

    // Упорядочивание по числу-номеру: компилятор выводит из него <, <=, >, >=.
    // Номера можно сортировать и сравнивать: room1 < room2
    [[nodiscard]] std::strong_ordering operator<=>(const BaseRoom& other) const;



    /*=============Содержательные методы================*/

    // Заселение гостя
    void CheckIn(std::shared_ptr<Guest> guest);
    // Выселение гостя
    void CheckOut();     
    // Уборка: номер из состояния "Требуется уборка" возвращается в "Свободен".
    // Бросает RoomOccupied, если в номере кто-то живёт
    void MarkCleaned();
    // Печатает номер, цену, статус и имя жильца (если есть)
    void PrintInfo() const; 
    // Свободен ли номер для заселения (обычный результат проверки, не ошибка)
    bool IsAvailable() const;

    // Меняет число-номер комнаты и возвращает новое значение.
    // Бросает InvalidRoomData, если новый номер <= 0
    int SetNumber(int number);

    /*=============Геттеры================*/

    // Номер комнаты
    [[nodiscard]] int GetNumber() const;

    // Цена за ночь
    [[nodiscard]] double GetPricePerNight() const;

    // Статус комнаты
    [[nodiscard]] std::string GetStatus() const;

    // Сколько номеров создано за время работы программы
    [[nodiscard]] static int GetUsedRooms();
};

// лр6 зад. 3: оператор вывода для иерархии номеров.
// Это свободная функция, друг не нужен: закрытых полей она не касается, описание даёт
// открытый GetDescription(). Сам оператор виртуальным быть не может (свободная функция
// не принадлежит классу), поэтому работу он поручает виртуальному методу: через BaseRoom&
// напечатается описание настоящего типа объекта (позднее связывание внутри
// статического выбора оператора). Пример: std::cout << *room;
std::ostream& operator<<(std::ostream& out, const BaseRoom& room);
