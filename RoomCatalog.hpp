#pragma once
#include "BaseRoom.hpp"
#include <concepts>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

// шаблонный класс - каталог номеров гостиницы.
// Параметр шаблона T - вид номеров в каталоге: 
// RoomCatalog<EconomyRoom>, RoomCatalog<LuxuryRoom> или общий RoomCatalog<BaseRoom>.

// Ограничение концептом std::derived_from: T - BaseRoom или его наследник. Благодаря ему внутри
// класса можно вызывать методы BaseRoom (IsAvailable): компилятор знает, что они есть.

// Неподходящий тип отклоняется сразу при инстанцировании, а не ошибкой в теле:
//      RoomCatalog<Guest> guests{ "К" };        // не компилируется: Guest не наследник BaseRoom
//      RoomCatalog<std::string> names{ "К" };   // это тоже

// Шаблон целиком находится в .hpp: компилятор создаёт RoomCatalog<EconomyRoom> там, где его
// встретил, и для этого ему нужен весь текст шаблона. Если разнести его на .hpp и .cpp,
// сборка закончится ошибкой компоновщика.
// Метод шаблона компилируется, только если он вызван
template<typename T>
    requires std::derived_from<T, BaseRoom>
class RoomCatalog
{
private:
    std::string m_name;                              // Название каталога
    std::unique_ptr<std::unique_ptr<T>[]> m_items;   // Каталог владеет номерами
    int m_count;                                     // Сколько номеров сейчас в массиве
    int m_capacity;                                  // На сколько элементов выделена память
    static constexpr int INITIAL_CAPACITY = 4;

    // Увеличение ёмкости: номера перекладываются, а не клонируются
    void ResizeArray()
    {
        const int newCapacity = m_capacity * 2;

        auto newArray = std::make_unique<std::unique_ptr<T>[]>(newCapacity);
        for (int i = 0; i < m_count; ++i)
        {
            newArray[i] = std::move(m_items[i]);
        }
        m_items = std::move(newArray);
        m_capacity = newCapacity;
    }

    // Проверка индекса для operator[] и ReleaseAt. Бросает std::out_of_range
    void CheckIndex(int index) const
    {
        if (index < 0 || index >= m_count)
        {
            throw std::out_of_range{ "индекс каталога вне диапазона: " + std::to_string(index) };
        }
    }

public:
    // Создаёт пустой каталог с названием. Бросает std::invalid_argument, если название пустое
    explicit RoomCatalog(std::string_view name)
        : m_name{ name }
        , m_items{ std::make_unique<std::unique_ptr<T>[]>(INITIAL_CAPACITY) }
        , m_count{ 0 }
        , m_capacity{ INITIAL_CAPACITY }
    {
        if (m_name.empty())
        {
            throw std::invalid_argument{ "название каталога не может быть пустым" };
        }
    }

    ~RoomCatalog() noexcept = default;

    /*===== Обычные (нешаблонные) методы =====*/
    // Всё, что им нужно, задано параметром класса T.

    // Принимает владение номером; при нехватке места расширяет массив
    void Add(std::unique_ptr<T> item)
    {
        if (!item)
        {
            throw std::invalid_argument{ "нельзя добавить в каталог пустой номер" };
        }
        if (m_count >= m_capacity)
        {
            ResizeArray();
        }
        m_items[m_count] = std::move(item);
        ++m_count;
    }

    // Номер по позиции. Возвращает точный тип T&, а не BaseRoom&: все методы наследника
    // доступны без dynamic_cast - выигрыш статического полиморфизма перед хранением всего
    // через базовый класс. Бросает std::out_of_range при неверном индексе
    [[nodiscard]] T& operator[](int index)
    {
        CheckIndex(index);
        return *m_items[index];
    }

    // Сколько номеров свободно (IsAvailable доступен по ограничению концепта)
    [[nodiscard]] int CountAvailable() const
    {
        int count = 0;
        for (int i = 0; i < m_count; ++i)
        {
            if (m_items[i]->IsAvailable())
            {
                ++count;
            }
        }
        return count;
    }

    // Изъять номер: владение уходит вызывающему коду, остальные сдвигаются влево.
    // Бросает std::out_of_range при неверном индексе
    [[nodiscard]] std::unique_ptr<T> ReleaseAt(int index)
    {
        CheckIndex(index);
        std::unique_ptr<T> item = std::move(m_items[index]);
        for (int i = index; i < m_count - 1; ++i)
        {
            m_items[i] = std::move(m_items[i + 1]);
        }
        --m_count;
        return item;
    }

    /*===== Шаблонный метод: свой параметр U помимо параметра класса T =====*/

    // Забирает все номера из другого каталога.
    // U обязан быть наследником T: общий каталог может забрать каталог эконома,
    // наоборот — нельзя. Для каждого U компилятор создаёт свою версию метода.
    template<typename U>
        requires std::derived_from<U, T>

    void TakeAll(RoomCatalog<U>& other)
    {
        while (other.Size() > 0)
        {
            Add(other.ReleaseAt(0));   // unique_ptr<U> -> unique_ptr<T>: U наследник T
        }
    }

    // Сколько номеров в каталоге
    [[nodiscard]] int Size() const
    {
        return m_count;
    }

    // Название каталога
    [[nodiscard]] std::string GetName() const
    {
        return m_name;
    }
};