#include "DomainExceptions.hpp"
#include "Guest.hpp"
#include "BaseRoom.hpp"
#include "EconomyRoom.hpp"
#include "StandardRoom.hpp"
#include "LuxuryRoom.hpp"
#include "IIncludedServices.hpp"
#include "Hotel.hpp"
#include "Rubles.hpp"
#include "Payment.hpp"
#include "HotelMath.hpp"
#include "DiscountCalculator.hpp"
#include "ICancellationPolicy.hpp"
#include "CancellationPolicies.hpp"
#include "Booking.hpp"

#include <algorithm>
#include <array>
#include <clocale>
#include <functional>
#include <iostream>
#include <iterator>
#include <list>
#include <memory>
#include <numeric>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// Обычная функция: std::function примет и её, а не только лямбду.
Rubles StaffDiscount(Rubles bill)
{
    return bill / 2;   // сотруднику 50%
}

int main()
{
    std::setlocale(LC_ALL, "Russian");

    std::cout << "\n=== 1. Контейнеры ===\n";

    Hotel hotel{ "Ромашка" };

    hotel.AddRoom(std::make_unique<LuxuryRoom>(301, 10000.0));
    hotel.AddRoom(std::make_unique<EconomyRoom>(101, 2500.0));
    hotel.AddRoom(std::make_unique<StandardRoom>(201, 5000.0));
    hotel.AddRoom(std::make_unique<EconomyRoom>(102, 2000.0));

    // vector<unique_ptr<BaseRoom>>: в одном контейнере объекты родителя и наследников
    std::cout << "-- vector<unique_ptr<BaseRoom>>: номеров " << hotel.GetRoomCount() << " --\n";
    hotel.PrintAvailableRooms();

    // array<ServicePrice, 4>: прайс-лист, размер известен при компиляции и не меняется
    std::cout << "-- array: прайс-лист --\n";
    hotel.PrintPriceList();

    // list<string>: очередь ожидания — гость может уйти из середины
    std::cout << "-- list<string>: очередь --\n";
    hotel.AddToWaitlist("Сидорова");
    hotel.AddToWaitlist("Петров");
    hotel.AddToWaitlist("Алексеев");
    hotel.PrintWaitlist();

    // map<string, Rubles>: долги по фамилии, обход по алфавиту
    std::cout << "-- map<string, Rubles>: долги --\n";
    hotel.AddDebt("Петров", Rubles{ 120 });
    hotel.AddDebt("Иванов", Rubles{ 30 });
    hotel.AddDebt("Сидорова", Rubles{ 15 });
    hotel.PrintDebts();
    std::cout << "Всего долгов: " << hotel.TotalDebt() << "\n";

    // span<const Rubles>: одна функция Total принимает и массив, и вектор, и их часть
    std::cout << "\n-- span: одно окно на разные хранилища --\n";
    const std::array<Rubles, 3> deposits{ Rubles{ 1000 }, Rubles{ 3000 }, Rubles{ 10000 } };
    const std::vector<Rubles> someBills{ Rubles{ 20500 }, Rubles{ 500 } };
    std::cout << "Total(array): " << Total(deposits) << "\n";
    std::cout << "Total(vector): " << Total(someBills) << "\n";
    std::cout << "Total(first(1)): " << Total(std::span{ someBills }.first(1)) << "\n";


    std::cout << "\n=== 2. Алгоритмы ===\n";

    // sort + лямбда-правило сравнения; transform — цены в отдельный вектор
    hotel.SortRoomsByPrice();
    std::cout << "После sort по цене: ";
    for (const double price : hotel.CollectPrices())
    {
        std::cout << price << " ";
    }
    std::cout << "\n";

    // min_element / max_element (второй — с проекцией)
    std::cout << "min_element: номер " << hotel.FindCheapestRoom()->GetNumber()
                << ", max_element: номер " << hotel.FindDearestRoom()->GetNumber() << "\n";

    // sort через operator<=> из ЛР 6; copy_if — подборка указателей без владения
    hotel.SortRoomsByNumber();
    std::cout << "После sort по номеру: ";
    for (const BaseRoom* room : hotel.CollectAvailableRooms())
    {
        std::cout << room->GetNumber() << " ";
    }
    std::cout << "\n";

    // find_if с захватом бюджета по значению
    std::cout << "find_if (свободный до 3000): номер "
                << hotel.FindAvailableUnderPrice(3000.0)->GetNumber() << "\n";

    // find + std::erase в списке; list::sort; copy — снимок очереди
    std::cout << "find: Петров в очереди? " << hotel.IsInWaitlist("Петров") << "\n";
    hotel.RemoveFromWaitlist("Петров");// std::erase = remove + erase

    std::cout << "после erase: Петров в очереди? " << hotel.IsInWaitlist("Петров")
                 << ", осталось " << hotel.WaitlistSize() << "\n";

    hotel.SortWaitlist(); // у списка свой sort
    const std::vector<std::string> archive = hotel.ArchiveWaitlist();   // std::copy

    std::cout << "copy (снимок очереди): ";
    for (const std::string& name : archive)
    {
        std::cout << name << " ";
    }
    std::cout << "\n";

    // remove_if + erase: отмена сразу нескольких услуг гостя
    auto ivanov = std::make_shared<Guest>("Иванов", "1234 567890");
    auto petrov = std::make_shared<Guest>("Петров", "9876 543210");

    ivanov->WithService("Завтрак").WithService("Парковка").WithService("Прачечная").WithService("Такси");
    const std::array<std::string, 2> toCancel{ "Парковка", "Такси" };

    std::cout << "remove_if + erase: убрано услуг " << ivanov->CancelServices(toCancel) << "\n";
    ivanov->PrintInfo();

    // any_of: есть ли номера, ожидающие уборки
    std::cout << "any_of (нужна уборка)? " << hotel.HasRoomsNeedingCleaning() << "\n";
    hotel.CheckInGuestToRoom(ivanov, 201);
    hotel.CheckInGuestToRoom(petrov, 101);

    petrov->RequestService("Прачечная");
    hotel.CheckOutFromRoom(201);
    hotel.CheckOutFromRoom(101);
    std::cout << "после выезда any_of (нужна уборка)? " << hotel.HasRoomsNeedingCleaning() << "\n";

    // Счета: accumulate внутри FormBill, sort без правила сравнения (operator<=> у Rubles)
    hotel.PrintBill(*ivanov, hotel.GetRoom(201), 4);
    hotel.IssueBill(*ivanov, hotel.GetRoom(201), 4);
    hotel.IssueBill(*petrov, hotel.GetRoom(101), 2);
    hotel.SortBills();

    std::cout << "Счета по возрастанию: ";
    for (const Rubles bill : hotel.GetBills())     // span на вектор счетов
    {
        std::cout << bill << " ";
    }
    std::cout << "\nTotalBills: " << hotel.TotalBills() << "\n";

    // erase_if для map: убрать погашенные долги
    hotel.PayDebt("Иванов", Rubles{ 30 });
    std::cout << "erase_if (погашенные долги): убрано записей " << hotel.ClearPaidDebts() << "\n";
    hotel.PrintDebts();


    std::cout << "\n=== 3. std::variant: способы оплаты ===\n";
    hotel.AddPayment(CashPayment{ Rubles{ 20500 }, Rubles{ 21000 } });
    hotel.AddPayment(CardPayment{ Rubles{ 500 }, "4421" });
    hotel.AddPayment(WriteOff{ "компенсация за неудобства" });

    hotel.PrintPayments();// visit + Overloaded: по лямбде на вариант
    std::cout << "Всего денег (списание не считается): " << hotel.TotalPaid() << "\n";

    CardPayment card{};
    if (hotel.FindCardPayment(card))
    {
        std::cout << "Первая оплата картой: *" << card.lastDigits << "\n";
    }
    else
    {
        std::cout << "Оплат картой не было\n";
    }

    // get_if — указатель или nullptr; get — ссылка или исключение
    Payment payment = CardPayment{ Rubles{ 500 }, "4421" };
    std::cout << "get_if<CardPayment>: " << (std::get_if<CardPayment>(&payment) != nullptr) << "\n";
    std::cout << "get_if<CashPayment>: " << (std::get_if<CashPayment>(&payment) != nullptr) << "\n";
    try
    {
        const CashPayment& cash = std::get<CashPayment>(payment);
    }
    catch (const std::bad_variant_access& error)
    {
        std::cout << "перехвачено: bad_variant_access — в variant лежит CardPayment\n";
    }

    // variant + map: непокрытый остаток счёта уходит в долг
    const Rubles rest = hotel.SettleBill("Кузнецов", Rubles{ 1000 },
        CashPayment{ Rubles{ 600 }, Rubles{ 600 } });
    std::cout << "Остаток в долг: " << rest << "\n";
    hotel.PrintDebts();
    try
    {
        hotel.SettleBill("Сидорова", Rubles{ 100 }, CashPayment{ Rubles{ 100 }, Rubles{ 50 } });
    }
    catch (const std::invalid_argument& error)
    {
        std::cout << "перехвачено: " << error.what() << "\n";
    }

    std::cout << "\n=== 4. Именованные лямбды в алгоритмах ===\n";
    const std::vector<double> prices = hotel.CollectPrices();

    const auto isCheap = [](double price) { return price <= 3000.0; };              // условие
    const auto byDescending = [](double left, double right) { return left > right; }; // правило
    const auto toRubles = [](double price) { return Rubles::FromAmount(price); };    // преобразование

    std::cout << "count_if (до 3000): " << std::ranges::count_if(prices, isCheap) << "\n";

    std::vector<double> sorted = prices;

    std::ranges::sort(sorted, byDescending);
    std::cout << "sort по убыванию: ";
    for (const double price : sorted) { std::cout << price << " "; }
    std::cout << "\n";

    std::vector<Rubles> money;

    std::ranges::transform(prices, std::back_inserter(money), toRubles);
    std::cout << "transform в деньги: ";
    for (const Rubles amount : money) { std::cout << amount << " "; }
    std::cout << "\n";

    // Представления внутри методов отеля: views::filter с захватом [this, &room]
    hotel.PrintPaidServices(*ivanov, hotel.GetRoom(201));

    // views::filter | views::transform + ranges::copy
    std::cout << "Должники больше 100 руб.: ";
    for (const std::string& name : hotel.CollectDebtorNames(Rubles{ 100 }))
    {
        std::cout << name << " ";
    }
    std::cout << "\n";

    std::cout << "\n=== 5. Захват по значению и по ссылке ===\n";
    double budget = 3000.0;
    const auto fitsByValue = [budget](double price) { return price <= budget; };   // копия
    const auto fitsByReference = [&budget](double price) { return price <= budget; }; // ссылка

    std::cout << "Бюджет " << budget << ": по значению "
        << std::ranges::count_if(prices, fitsByValue) << ", по ссылке "
        << std::ranges::count_if(prices, fitsByReference) << "\n";

    budget = 12000.0;   // переменная изменилась после создания лямбд
    std::cout << "Бюджет " << budget << ": по значению "
        << std::ranges::count_if(prices, fitsByValue) << " (старый бюджет), по ссылке "
        << std::ranges::count_if(prices, fitsByReference) << " (новый бюджет)\n";

    // mutable: меняется захваченная копия, внешняя переменная — нет
    int attempts = 0;
    auto tryNext = [attempts](std::string_view name) mutable
        {
            ++attempts;
            std::cout << "  попытка " << attempts << " для " << name << "\n";
        };

    tryNext("Иванов");
    tryNext("Иванов");
    std::cout << "Снаружи attempts = " << attempts << "\n";

    // [this] в методе класса: лямбда читает поле m_debtLimit, порог меняется — результат тоже
    std::cout << "Порог " << hotel.GetDebtLimit() << ": должников свыше порога "
                << hotel.CountDebtorsOverLimit() << "\n";

    hotel.SetDebtLimit(Rubles{ 100 });
    std::cout << "Порог " << hotel.GetDebtLimit() << ": должников свыше порога "
                << hotel.CountDebtorsOverLimit() << "\n";

    hotel.SetDebtLimit(Rubles{ 500 });
    std::cout << "Порог " << hotel.GetDebtLimit() << ": должников свыше порога "
                << hotel.CountDebtorsOverLimit() << "\n";


    std::cout << "\n=== 6. std::function в поле ===\n";
    const Rubles bill{ 20500 };

    DiscountCalculator calculator{ [](Rubles) { return Rubles{}; } };
    std::cout << "Без скидки: " << calculator.DiscountFor(bill)
                << " -> " << calculator.TotalFor(bill) << "\n";

    calculator.SetRule([](Rubles amount) { return amount / 10; });
    std::cout << "Постоянный гость 10%: " << calculator.DiscountFor(bill)
                << " -> " << calculator.TotalFor(bill) << "\n";

    calculator.SetRule([](Rubles amount) { return std::min(amount / 5, Rubles{ 5000 }); });
    std::cout << "Промо 20% (<=5000):  " << calculator.DiscountFor(bill)
                << " -> " << calculator.TotalFor(bill) << "\n";

    std::cout << "Тот же промо, счёт 60500: скидка "
                << calculator.DiscountFor(Rubles{ 60500 }) << " — сработал потолок\n";

    // Правило с состоянием: процент захвачен по значению (лямбда живёт в поле)
    const int loyaltyPercent = 15;
    calculator.SetRule([loyaltyPercent](Rubles amount) { return amount * loyaltyPercent / 100; });
    std::cout << "Лояльность 15%: " << calculator.DiscountFor(bill) << "\n";

    calculator.SetRule(StaffDiscount);   // обычная функция, не лямбда
    std::cout << "Сотруднику 50%: " << calculator.DiscountFor(bill) << "\n";

    try
    {
        std::function<Rubles(Rubles)> empty;
        std::cout << empty(bill) << "\n";
    }
    catch (const std::bad_function_call& error)
    {
        std::cout << "перехвачено: bad_function_call — правило не задано\n";
    }
    try
    {
        calculator.SetRule(nullptr);
    }
    catch (const std::invalid_argument& error)
    {
        std::cout << "перехвачено: " << error.what() << " — прежнее правило сохранено: "
            << calculator.DiscountFor(bill) << "\n";
    }

    std::cout << "\n=== 7. Обобщённая лямбда ===\n";

    // Параметр auto: operator() инстанцируется на каждый тип контейнера
    const auto printAll = [](const auto& container)
        {
            for (const auto& element : container)
            {
                std::cout << element << "; ";
            }
            std::cout << "\n";
        };

    const std::list<std::string> queue{ archive.begin(), archive.end() };
    std::cout << "list<string>: "; printAll(queue);
    std::cout << "vector<double>: "; printAll(prices);
    std::cout << "vector<Rubles>: "; printAll(money);

    // C++20: параметр шаблона назван явно — принимается только вектор
    const auto printVector = []<typename T>(const std::vector<T>&values)
    {
        std::cout << "вектор из " << values.size() << " элем.: ";
        for (const T& value : values) { std::cout << value << " "; }
        std::cout << "\n";
    };
    printVector(money);
    printVector(prices);

    const auto average = []<Numeric T>(const std::vector<T>&values) -> double
    {
        if (values.empty())
        {
            throw std::invalid_argument{ "среднее от пустого вектора" };
        }
        return std::accumulate(values.begin(), values.end(), 0.0)
            / static_cast<double>(values.size());
    };
    std::cout << "Средняя цена номера: " << average(prices) << "\n";
    // average(money); - не скомпилируется: Rubles не удовлетворяет Numeric

    // Обобщённая лямбда в std::visit — внутри Hotel::TotalPaid
    std::cout << "TotalPaid (обобщённая лямбда в visit): " << hotel.TotalPaid() << "\n";


    std::cout << "\nСоздано номеров за программу: " << BaseRoom::GetUsedRooms() << "\n";
    std::cout << "=== Конец ===\n";
    return 0;
}