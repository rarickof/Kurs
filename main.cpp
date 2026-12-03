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
#include "Rubles.hpp"
#include "HotelMath.hpp"
#include "RoomCatalog.hpp"

#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <stdexcept>
#include <clocale>

int main()
{
    std::setlocale(LC_ALL, "Russian");


    // Версии выбирает компилятор по числу и типам аргументов (статический полиморфизм).
    std::cout << "\n=== 1. Перегрузка функций и методов ===\n";

    Hotel hotel{ "Ромашка" };
    hotel.AddRoom(std::make_unique<EconomyRoom>(101, 2000.0));
    hotel.AddRoom(std::make_unique<StandardRoom>(201, 5000.0));
    hotel.AddRoom(std::make_unique<LuxuryRoom>(301, 10000.0));

    auto guest = std::make_shared<Guest>("Иван Иванов", "1234 567890");
    auto second = std::make_shared<Guest>("Пётр Петров", "9876 543210");

    // CheckInGuestToRoom: разное ЧИСЛО параметров
    hotel.CheckInGuestToRoom(guest, 201);   // 2 аргумента -> конкретный номер
    hotel.CheckInGuestToRoom(second);       // 1 аргумент  -> первый свободный (101)

    guest->WithService("Завтрак").WithService("Парковка").WithService("Прачечная");
    hotel.CheckOutFromRoom(201);

    // FormBill: разный ТИП второго параметра (ссылка на номер / число-номер)
    std::cout << "FormBill(guest, room, 4): " << hotel.FormBill(*guest, hotel.GetRoom(201), 4) << "\n";
    std::cout << "FormBill(guest, 201, 4):  " << hotel.FormBill(*guest, 201, 4) << "\n";

    // CancelService: строка -> по названию, число -> по позиции в списке
    guest->CancelService("Парковка");
    guest->CancelService(0);
    guest->PrintInfo();

    // Перегрузка без номера: свободных номеров не осталось -> исключение
    auto third = std::make_shared<Guest>("Сидоров А.", "1111 111111");
    hotel.CheckInGuestToRoom(third);        // займёт 301
    try
    {
        auto fourth = std::make_shared<Guest>("Алексеев Б.", "2222 222222");
        hotel.CheckInGuestToRoom(fourth);
    }
    catch (const NoAvailableRoom& error)
    {
        std::cout << "перехвачено: " << error.what() << " — гость поставлен в очередь\n";
    }


    std::cout << "\n=== 2. Перегрузка операторов ===\n";

    // Арифметика денег: + и +=, * и *= (составные — методы, бинарные — свободные функции)
    const Rubles nightPrice{ 5000 };
    const Rubles laundry{ 500 };
    Rubles bill = nightPrice * 4 + laundry;
    std::cout << "5000 * 4 + 500 = " << bill << "\n";

    bill += Rubles{ 0, 99 };
    std::cout << "после += 0,99: " << bill << "\n";

    Rubles penalty{ 2500 };
    penalty *= 2;
    std::cout << "штраф *= 2: " << penalty << "\n";
    std::cout << "4 * 5000 = " << (4 * nightPrice) << "\n";   // число слева — симметрия

    // Все шесть сравнений из одного operator<=> = default
    const Rubles fine{ 10 };
    const Rubles deposit{ 250, 50 };
    std::cout << "fine < deposit:  " << (fine < deposit) << "\n";
    std::cout << "fine == 10 руб:  " << (fine == Rubles{ 10 }) << "\n";
    std::cout << "fine != deposit: " << (fine != deposit) << "\n";
    std::cout << "deposit >= fine: " << (deposit >= fine) << "\n";

    // Сравнение номеров по содержимому: == и <=> идут по одному полю (числу-номеру)
    EconomyRoom roomA{ 111, 2000.0 };
    EconomyRoom roomB{ 111, 3500.0 };   // цена другая, номер тот же
    LuxuryRoom  roomC{ 311, 10000.0 };
    std::cout << "roomA == roomB: " << (roomA == roomB) << "\n";
    std::cout << "roomA != roomC: " << (roomA != roomC) << "\n";   // != выведен из ==
    std::cout << "roomA <  roomC: " << (roomA < roomC) << "\n";
    const BaseRoom& asBase = roomA;
    std::cout << "asBase == roomB: " << (asBase == roomB) << "\n";

    // Не скомпилируется: explicit запрещает неявное превращение числа в сумму
    // Rubles total = 10;
    // Rubles sum = fine + 5;

    std::cout << "\n=== 3. Дружественные функции (operator<<) ===\n";

    // Rubles: operator<< — друг класса, ему нужны закрытые копейки.
    // Друга объявляет сам класс, поэтому инкапсуляция не нарушается.
    const Rubles billMoney = Rubles::FromAmount(hotel.FormBill(*guest, 201, 4));

    std::cout << "Счёт в деньгах: " << billMoney << "\n";
    std::cout << "Штраф: " << penalty << "\n";

    // Иерархия: operator<< — свободная функция, друг не нужен (GetDescription открытый).
    // Сам оператор не виртуальный, но делегирует виртуальному методу -> позднее связывание.
    std::unique_ptr<BaseRoom> rooms[3];
    rooms[0] = std::make_unique<EconomyRoom>(112, 2100.0);
    rooms[1] = std::make_unique<StandardRoom>(212, 5100.0);
    rooms[2] = std::make_unique<LuxuryRoom>(312, 11000.0);
    for (const auto& room : rooms)
    {
        std::cout << *room << "\n";
    }

    const BaseRoom& ref = *rooms[2];
    std::cout << "Через ссылку на базу: " << ref << "\n";

    std::cout << "\n=== 4. Шаблонная функция Percent ===\n";

    Hotel branch{ "Филиал" };
    branch.AddRoom(std::make_unique<EconomyRoom>(121, 2000.0));
    branch.AddRoom(std::make_unique<EconomyRoom>(122, 2000.0));
    branch.AddRoom(std::make_unique<StandardRoom>(221, 5000.0));
    branch.AddRoom(std::make_unique<LuxuryRoom>(321, 10000.0));

    auto branchGuest = std::make_shared<Guest>("Кузнецов В.", "4444 444444");
    branch.CheckInGuestToRoom(branchGuest, 121);

    // Версия Percent<int>: создана отдельная версия кода для int
    const int occupied = branch.GetRoomCount() - branch.CountAvailable();

    std::cout << "Занято " << occupied << " из " 
              << branch.GetRoomCount() << ": "
              << Percent(occupied, branch.GetRoomCount()) << "%\n";

    // Версия Percent<double>: вторая инстанциация того же шаблона
    const double total = hotel.FormBill(*guest, 201, 4);
    const double paid = 5000.0;
    std::cout << "Оплачено " << paid << " из " << total << ": " << Percent(paid, total) << "%\n";

    // Аргументы разных типов: T указан явно, int приводится к double
    std::cout << "Percent<double>(3, 12.0) = " << Percent<double>(3, 12.0) << "%\n";

    // Нарушение правила: деление на ноль
    try
    {
        std::cout << Percent(1, 0) << "\n";
    }
    catch (const std::invalid_argument& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    std::cout << "\n=== 5. Шаблонный класс RoomCatalog<T> ===\n";

    // Три инстанцирования шаблона: T = EconomyRoom, StandardRoom, BaseRoom
    RoomCatalog<EconomyRoom> economyCatalog{ "Эконом" };
    economyCatalog.Add(std::make_unique<EconomyRoom>(131, 2000.0));
    economyCatalog.Add(std::make_unique<EconomyRoom>(132, 2200.0));

    RoomCatalog<StandardRoom> standardCatalog{ "Стандарт" };
    standardCatalog.Add(std::make_unique<StandardRoom>(231, 5000.0));

    RoomCatalog<BaseRoom> fundCatalog{ "Весь фонд" };
    fundCatalog.Add(std::make_unique<LuxuryRoom>(331, 10000.0));
    fundCatalog.Add(std::make_unique<LuxuryRoom>(332, 12000.0));

    // operator[] возвращает точный тип T&: методы наследника доступны без dynamic_cast
    std::cout << "\n economyCatalog[0].GetKind(): " 
                << economyCatalog[0].GetKind() << "\n";

    std::cout << "fundCatalog[0].GetKind(): " 
                << fundCatalog[0].GetKind() << "\n";

    std::cout << "economyCatalog[0]: " 
                << economyCatalog[0] << "\n";

    // Обычные (нешаблонные) методы
    std::cout << "Каталог \"" << economyCatalog.GetName() 
              << "\": свободно "
              << economyCatalog.CountAvailable() 
              << " из " << economyCatalog.Size() << "\n";

    // шаблонный метод TakeAll<U>: свой параметр U помимо параметра класса T
    fundCatalog.TakeAll(economyCatalog);    // U = EconomyRoom
    fundCatalog.TakeAll(standardCatalog);   // U = StandardRoom

    std::cout << "После TakeAll: фонд=" << fundCatalog.Size()
                << ", эконом=" << economyCatalog.Size()
                << ", стандарт=" << standardCatalog.Size() << "\n";

    // Виртуальные методы по-прежнему дают позднее связывание через BaseRoom&
    auto catalogGuest = std::make_shared<Guest>("Смирнов Д.", "5555 555555");
    fundCatalog[0].CheckIn(catalogGuest);

    std::cout << "Свободно в фонде: " << fundCatalog.CountAvailable()
                << " из " << fundCatalog.Size() << "\n";

    for (int i = 0; i < fundCatalog.Size(); ++i)
    {
        std::cout << "  " << fundCatalog[i] << "\n";
    }

    // ReleaseAt — обычный метод: владение номером уходит вызывающему коду
    std::unique_ptr<BaseRoom> taken = fundCatalog.ReleaseAt(fundCatalog.Size() - 1);
    std::cout << "Изъят номер " << taken->GetNumber()
                << ", осталось " << fundCatalog.Size() << "\n";

    std::cout << "Доля свободных в фонде: "
         << Percent(fundCatalog.CountAvailable(), fundCatalog.Size()) << "%\n";

    // Проверка границ индекса
    try
    {
        std::cout << fundCatalog[100].GetNumber() << "\n";
    }
    catch (const std::out_of_range& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    std::cout << "\nСоздано номеров за программу: " << BaseRoom::GetUsedRooms() << "\n";
    std::cout << "=== Конец ===\n";
    return 0;
}