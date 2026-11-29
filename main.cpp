#include "DomainExceptions.hpp"
#include "Guest.hpp"
#include "BaseRoom.hpp"
#include "EconomyRoom.hpp"
#include "StandardRoom.hpp"
#include "LuxuryRoom.hpp"
#include "IIncludedServices.hpp"
#include "Hotel.hpp"
#include "ICancellationPolicy.hpp"
#include "CancellationPolicies.hpp"
#include "Booking.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <clocale>

int main()
{
    std::setlocale(LC_ALL, "Russian");

    // Эконом интерфейс IIncludedServices НЕ реализует.
    EconomyRoom economy{ 101, 2000.0 };
    StandardRoom standard{ 201, 5000.0 };
    LuxuryRoom luxury{ 301, 10000.0 };


    // IIncludedServices: только чисто виртуальный метод и виртуальный деструктор, полей нет.
    // Работаем через ссылки на интерфейс — конкретный класс здесь не важен.

    std::cout << "\n=== 1. Интерфейс IIncludedServices ===\n";

    const IIncludedServices& standardTariff = standard;
    const IIncludedServices& luxuryTariff = luxury;
    std::cout << "Стандарт включает завтрак: " << standardTariff.IncludesService("Завтрак") << "\n";
    std::cout << "Стандарт включает парковку: " << standardTariff.IncludesService("Парковка") << "\n";
    std::cout << "Люкс включает парковку: " << luxuryTariff.IncludesService("Парковка") << "\n";


    // Hotel::PriceUnderTariff принимает const IIncludedServices& и не знает,
    // Стандарт перед ним или Люкс. Новая категория с этим интерфейсом заработает без правок.

    std::cout << "\n=== 2. Функция, работающая через интерфейс ===\n";
    std::cout << "Стандарт, завтрак: " << Hotel::PriceUnderTariff(standard, "Завтрак") << "\n";
    std::cout << "Люкс, парковка: " << Hotel::PriceUnderTariff(luxury, "Парковка") << "\n";
    std::cout << "Стандарт, такси: " << Hotel::PriceUnderTariff(standard, "Такси") << "\n";

    // StandardRoom : public BaseRoom, public IIncludedServices
    // Один объект виден через два базовых типа: состояние (BaseRoom) и контракт (интерфейс).

    std::cout << "\n=== 3. Множественное наследование ===\n";
    BaseRoom& asRoom = standard;
    const IIncludedServices& asContract = standard;
    std::cout << "Как номер (BaseRoom): " << asRoom.GetDescription() << "\n";
    std::cout << "Как тариф (IIncludedServices): завтрак включён = "  << asContract.IncludesService("Завтрак") << "\n";


    std::cout << "\n=== 4. Раннее и позднее связывание ===\n";
    BaseRoom& room = economy;   // тот же объект, но ссылка базового типа
    // GetKind() НЕ виртуальный: версия выбирается при компиляции по типу ссылки

    std::cout << "economy.GetKind(): " << economy.GetKind() << "\n";
    std::cout << "room.GetKind(): " << room.GetKind() << "\n";

    // GetDescription() виртуальный: версия выбирается во время работы по типу объекта
    std::cout << "room.GetDescription(): " << room.GetDescription() << "\n";

    std::cout << "\n=== 6. Конфигурирование объекта поведения ===\n";
    // Статическое конфигурирование — правило задаётся при создании и дальше не меняется
    Booking booking{ "Иван Иванов", 201, 5000.0, std::make_unique<StandardCancellation>() };
    std::cout << "Стандарт, отмена за 30 ч: " << booking.CancellationPenalty(30) << "\n";
    
    // Динамическое конфигурирование — правило меняется во время работы
    booking.SetPolicy(std::make_unique<EconomyCancellation>());
    std::cout << "Эконом, отмена за 30 ч: " << booking.CancellationPenalty(30) << "\n";
    std::cout << "Эконом, отмена за 10 ч: " << booking.CancellationPenalty(10) << "\n";

    booking.SetPolicy(std::make_unique<FreeCancellation>());
    std::cout << "Промо, отмена за 10 ч: " << booking.CancellationPenalty(10) << "\n";


    std::cout << "\n=== 7. Исключения ===\n";
    Hotel hotel{ "Ромашка" }; // отель владеет своими номерами (отдельные объекты)
    hotel.AddRoom(std::make_unique<EconomyRoom>(101, 2000.0));
    hotel.AddRoom(std::make_unique<StandardRoom>(201, 5000.0));
    hotel.AddRoom(std::make_unique<LuxuryRoom>(301, 10000.0));

    auto guest = std::make_shared<Guest>("Иван Иванов", "1234 567890");
    auto second = std::make_shared<Guest>("Пётр Петров", "9876 543210");

    // Успешные действия
    hotel.CheckInGuestToRoom(guest, 201);
    guest->WithService("Завтрак").WithService("Парковка").WithService("Прачечная");

    // Нарушение: номер занят
    try
    {
        hotel.CheckInGuestToRoom(second, 201);
    }
    catch (const RoomOccupied& error)          // частный тип — первым
    {
        std::cout << "перехвачено: " << error.what() << " — гость поставлен в очередь\n"; //what - возращает поясняющую стркоку
    }
    catch (const std::exception& error)        // общий — последним
    {
        std::cout << "ошибка: " << error.what() << "\n";
    }
    hotel.GetRoom(201).PrintInfo();            // строгая гарантия: состояние не изменилось

    // Нарушение: услуга уже заказана
    try
    {
        guest->RequestService("Завтрак");
    }
    catch (const DuplicateService& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    // Нарушение: минимальный срок Люкса
    try
    {
        std::cout << hotel.FormBill(*guest, hotel.GetRoom(301), 1) << "\n";
    }
    catch (const MinStayViolation& error)
    {
        std::cout << "перехвачено: " << error.what() << " — предлагаем Стандарт\n";
    }

    // Нарушение: дубликат номера в отеле
    try
    {
        hotel.AddRoom(std::make_unique<EconomyRoom>(201, 4000.0));
    }
    catch (const DuplicateRoom& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    // Нарушение: услуги нет в прайс-листе отеля
    try
    {
        std::cout << hotel.ServicePriceFor(hotel.GetRoom(101), "Караоке") << "\n";
    }
    catch (const UnknownService& error)
    {
        std::cout << "перехвачено: " << error.what() << " — услуги нет в прайсе\n";
    }

    // Срабатывает общий обработчик : std::invalid_argument
    try
    {
        hotel.AddRoom(nullptr);
    }
    catch (const DuplicateRoom& error)
    {
        std::cout << "перехвачено (частный): " << error.what() << "\n";
    }
    catch (const std::exception& error)
    {
        std::cout << "перехвачено (общий): " << error.what() << "\n";
    }

    // Логическая ошибка: объект с неверными данными не создаётся вовсе
    try
    {
        EconomyRoom bad{ -5, 2000.0 };
    }
    catch (const InvalidRoomData& error)
    {
        std::cout << "перехвачено: " << error.what() << " — номер не создан\n";
    }

    // Свёртка стека и RAII: Booking и его политика уничтожаются при исключении,
    // деструкторы и перемещающие операции помечены noexcept, поэтому утечек нет
    try
    {
        Booking temp{ "Пётр Петров", 301, 10000.0, std::make_unique<StandardCancellation>() };
        std::cout << temp.CancellationPenalty(-1) << "\n";   // часы < 0
    }
    catch (const InvalidBookingData& error)
    {
        std::cout << "перехвачено: " << error.what() << " — Booking уничтожен свёрткой стека\n";
    }

    // Выезд и счёт (правило формирования счёта: только после выезда)
    hotel.CheckOutFromRoom(201);
    hotel.PrintBill(*guest, hotel.GetRoom(201), 4);

    // Нарушение: повторный выезд
    try
    {
        hotel.CheckOutFromRoom(201);
    }
    catch (const RoomEmpty& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    // Нарушение: номера нет в отеле
    try
    {
        hotel.CheckOutFromRoom(999);
    }
    catch (const RoomNotFound& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    std::cout << "\nСоздано номеров за программу: " << BaseRoom::GetUsedRooms() << "\n";
    std::cout << "=== Конец ===\n";
    return 0;
}