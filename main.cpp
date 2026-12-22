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
#include <clocale>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

/*=============Демонстрационные данные: название и номера отеля при запуске=============*/


// Название отеля, с которым приложение запускается
constexpr const char* DEMO_HOTEL_NAME = "Ромашка";

// Эконом-номер на первом этаже
constexpr int DEMO_ECONOMY_NUMBER = 101;
constexpr double DEMO_ECONOMY_PRICE = 2500.0;

// Второй эконом-номер, дешевле первого
constexpr int DEMO_ECONOMY_SECOND_NUMBER = 102;
constexpr double DEMO_ECONOMY_SECOND_PRICE = 2000.0;

// Стандарт-номер: завтрак входит в стоимость проживания
constexpr int DEMO_STANDARD_NUMBER = 201;
constexpr double DEMO_STANDARD_PRICE = 5000.0;

// Люкс: завтрак и парковка в тарифе, плюс наценка за премиум-обслуживание
constexpr int DEMO_LUXURY_NUMBER = 301;
constexpr double DEMO_LUXURY_PRICE = 10000.0;

/*=============Константы правил скидок (лр 7: правило хранится в std::function)=============*/

// Скидка постоянного гостя, процентов от суммы счёта
constexpr int LOYALTY_DISCOUNT_PERCENT = 10;

// Скидка по промо-акции, процентов от суммы счёта
constexpr int PROMO_DISCOUNT_PERCENT = 20;

// Скидка сотруднику: сумма счёта делится на это число (половина)
constexpr int STAFF_DISCOUNT_SHARE = 2;

// Потолок промо-скидки, рублей: скидка больше этой суммы не даётся
constexpr long long PROMO_DISCOUNT_CAP_RUBLES = 5000;

// Столько процентов составляет целая сумма: процент / TOTAL_PERCENTS - доля скидки
constexpr int TOTAL_PERCENTS = 100;

/*=============Пункты главного меню=============*/

constexpr int MENU_ROOMS = 1;     // номера
constexpr int MENU_GUESTS = 2;    // гости и услуги
constexpr int MENU_STAY = 3;      // заселение и выселение
constexpr int MENU_WAITLIST = 4;  // очередь ожидания
constexpr int MENU_DEBTS = 5;     // долги гостей
constexpr int MENU_BILLING = 6;   // счета и оплата
constexpr int MENU_BOOKING = 7;   // бронирование
constexpr int MENU_DISCOUNT = 8;  // скидки
constexpr int MENU_STATS = 9;     // статистика
constexpr int MENU_EXIT = 0;      // выход из приложения

// Гости приложения: имя -> гость. map выбран потому, что нужен быстрый поиск
// по имени, а обход списка гостей идёт по алфавиту
using GuestRegistry = std::map<std::string, std::shared_ptr<Guest>>;

/*=============Ввод с консоли=============*/

// Сообщение при вводе не числа
constexpr const char* NOT_A_NUMBER = "  Ошибка: ожидается число, повторите ввод.\n";

// Сообщение при закрытом вводе (конец файла, Ctrl+Z + Enter)
constexpr const char* INPUT_CLOSED = "\nВвод из консоли закрыт. Работа приложения завершена.\n";

// Что делать при закрытом вводе: данных больше не будет, продолжать нельзя.
// Печатает сообщение и завершает приложение с нулевым кодом
void OnInputClosed()
{
    std::cout << INPUT_CLOSED;
    std::exit(0);
}

// Печатает приглашение и читает строку целиком
std::string ReadLine(const std::string& prompt)
{
    std::cout << prompt;
    std::string line{};
    if (!std::getline(std::cin, line))
    {
        OnInputClosed();
    }
    return line;
}

// Печатает приглашение и читает целое число; неверный ввод повторяется
int ReadInt(const std::string& prompt)
{
    while (true)
    {
        std::cout << prompt;
        int value{};
        if (std::cin >> value)
        {
            // Дочитываем остаток строки, чтобы следующий getline не получил «хвост»
            std::string restOfLine{};
            std::getline(std::cin, restOfLine);
            return value;
        }

        // Поток в состоянии ошибки: снимаем флаги и выбрасываем неверную строку целиком
        std::cin.clear();
        std::string garbage{};
        if (!std::getline(std::cin, garbage))
        {
            OnInputClosed();
        }
        std::cout << NOT_A_NUMBER;
    }
}

// Печатает приглашение и читает целое число не меньше нуля
int ReadNonNegativeInt(const std::string& prompt)
{
    while (true)
    {
        const int value = ReadInt(prompt);
        if (value >= 0)
        {
            return value;
        }
        std::cout << "  Ошибка: число должно быть не меньше нуля.\n";
    }
}

// Печатает приглашение и читает вещественное число; неверный ввод повторяется.
// Десятичный разделитель - точка (например, 2500.50)
double ReadDouble(const std::string& prompt)
{
    while (true)
    {
        std::cout << prompt;
        double value{};
        if (std::cin >> value)
        {
            // Дочитываем остаток строки, чтобы следующий getline не получил «хвост»
            std::string restOfLine{};
            std::getline(std::cin, restOfLine);
            return value;
        }

        // Поток в состоянии ошибки: снимаем флаги и выбрасываем неверную строку целиком
        std::cin.clear();
        std::string garbage{};
        if (!std::getline(std::cin, garbage))
        {
            OnInputClosed();
        }
        std::cout << NOT_A_NUMBER;
    }
}

// Печатает приглашение и читает вещественное число строго больше нуля
double ReadPositiveDouble(const std::string& prompt)
{
    while (true)
    {
        const double value = ReadDouble(prompt);
        if (value > 0.0)
        {
            return value;
        }
        std::cout << "  Ошибка: число должно быть больше нуля.\n";
    }
}

/*=============Вспомогательные операции=============*/

// Печатает заголовок раздела
void PrintTitle(const std::string& title)
{
    std::cout << "\n=== " << title << " ===\n";
}

// Гость по имени; пустой указатель, если гостя с таким именем нет
std::shared_ptr<Guest> FindGuestOrNull(const GuestRegistry& guests, const std::string& guestName)
{
    // find, а не operator[]: поиск не должен регистрировать нового гостя
    const auto found = guests.find(guestName);
    return found == guests.end() ? nullptr : found->second;
}

// Запрашивает имя и возвращает гостя; пустой указатель, если такого нет
std::shared_ptr<Guest> PickGuest(const GuestRegistry& guests)
{
    const std::string name = ReadLine("Имя гостя: ");
    std::shared_ptr<Guest> guest = FindGuestOrNull(guests, name);
    if (!guest)
    {
        std::cout << "Гостя \"" << name << "\" нет в списке (зарегистрируйте его в разделе «гости и услуги»).\n";
    }
    return guest;
}

// Читает денежную сумму: рубли и копейки отдельными целыми числами
Rubles ReadRubles(const std::string& prompt)
{
    while (true)
    {
        const long long rubles = static_cast<long long>(ReadInt(prompt + ", руб.: "));
        const int kopecks = ReadInt(prompt + ", копейки (0..99): ");
        try
        {
            return Rubles{ rubles, kopecks };
        }
        catch (const InvalidMoneyData& error)
        {
            std::cout << "  " << error.what() << ", повторите ввод.\n";
        }
    }
}

// Способ оплаты, собранный из ответов пользователя
Payment ReadPayment(const Rubles bill)
{
    PrintTitle("Способ оплаты");
    std::cout << "  1 - наличные (сумма счёта: " << bill << ")\n"
        << "  2 - банковская карта\n"
        << "  3 - списание (компенсация, счёт закрывается целиком)\n";

    switch (ReadInt("Выбор: "))
    {
    case 1:
    {
        const Rubles given = ReadRubles("Внесено");
        return CashPayment{ bill, given };
    }
    case 2:
    {
        const std::string digits = ReadLine("Последние 4 цифры карты: ");
        return CardPayment{ bill, digits };
    }
    case 3:
    {
        const std::string reason = ReadLine("Причина списания: ");
        return WriteOff{ reason };
    }
    default:
        throw std::invalid_argument{ "нет такого способа оплаты" };
    }
}

// Правило отмены брони, выбранное пользователем; владение переходит к брони
std::unique_ptr<ICancellationPolicy> ReadCancellationPolicy()
{
    PrintTitle("Правило отмены брони");
    std::cout << "  1 - стандарт: бесплатно не позднее чем за 48 часов\n"
        << "  2 - эконом: бесплатно не позднее чем за 24 часа, иначе половина ночи\n"
        << "  3 - промо: отмена бесплатна в любой момент\n";

    switch (ReadInt("Выбор: "))
    {
    case 1:
        return std::make_unique<StandardCancellation>();
    case 2:
        return std::make_unique<EconomyCancellation>();
    case 3:
        return std::make_unique<FreeCancellation>();
    default:
        throw std::invalid_argument{ "нет такого правила отмены" };
    }
}

// Бронирование по номеру в списке; nullptr, если номер неверный
Booking* FindBookingOrNull(std::vector<Booking>& bookings, int index)
{
    if (index < 0 || static_cast<std::size_t>(index) >= bookings.size())
    {
        std::cout << "Брони с номером " << index << " нет.\n";
        return nullptr;
    }
    return &bookings[static_cast<std::size_t>(index)];
}

// Печатает список бронирований с порядковыми номерами
void PrintBookings(const std::vector<Booking>& bookings)
{
    if (bookings.empty())
    {
        std::cout << "Бронирований нет.\n";
        return;
    }
    PrintTitle("Бронирования");
    int index = 0;
    for (const Booking& booking : bookings)
    {
        std::cout << "  " << index << ": гость " << booking.GetGuestName()
            << ", номер " << booking.GetRoomNumber()
            << ", цена ночи " << booking.GetNightPrice() << " руб.\n";
        ++index;
    }
}

/*=============Интерактивные операции=============*/

// Читает категорию, число и цену, добавляет новый номер в отель
void AddRoomInteractive(Hotel& hotel)
{
    PrintTitle("Добавление номера");
    std::cout << "Категория: 1 - эконом, 2 - стандарт (завтрак в тарифе),"
        " 3 - люкс (завтрак и парковка в тарифе, минимум 2 ночи)\n";
    const int category = ReadInt("Выбор: ");
    const int number = ReadInt("Число-номер комнаты (> 0): ");
    const double price = ReadPositiveDouble("Цена за ночь (руб., разделитель - точка): ");

    switch (category)
    {
    case 1:
        hotel.AddRoom(std::make_unique<EconomyRoom>(number, price));
        break;
    case 2:
        hotel.AddRoom(std::make_unique<StandardRoom>(number, price));
        break;
    case 3:
        hotel.AddRoom(std::make_unique<LuxuryRoom>(number, price));
        break;
    default:
        std::cout << "Нет такой категории, номер не добавлен.\n";
        break;
    }
}

// Читает имя и паспорт, регистрирует нового гостя
void AddGuestInteractive(GuestRegistry& guests)
{
    PrintTitle("Регистрация гостя");
    const std::string name = ReadLine("Имя гостя: ");
    if (guests.contains(name))
    {
        std::cout << "Гость с таким именем уже зарегистрирован.\n";
        return;
    }
    const std::string passport = ReadLine("Паспорт (серия и номер): ");

    // make_shared создаёт гостя; при пустом имени или паспорте бросит InvalidGuestData
    guests[name] = std::make_shared<Guest>(name, passport);
    std::cout << " Гость " << name << " зарегистрирован.\n";
}

// Заказывает выбранному гостю услугу из прайс-листа
void RequestServiceInteractive(Hotel& hotel, const GuestRegistry& guests)
{
    std::shared_ptr<Guest> guest = PickGuest(guests);
    if (!guest)
    {
        return;
    }
    hotel.PrintPriceList();
    const std::string service = ReadLine("Название услуги: ");

    try
    {
        // Проверка по прайс-листу: неизвестной услуги не будет ни в счёте, ни в списке гостя
        const double price = hotel.BaseServicePrice(service);
        guest->RequestService(service);
        std::cout << "  Цена по прайс-листу: " << price << " руб.\n";
    }
    catch (const UnknownService&)
    {
        std::cout << "Услуги \"" << service << "\" нет в прайс-листе отеля.\n";
        return;
    }
}

// Заселяет гостя в номер (версия выбирается в подменю)
void CheckInInteractive(Hotel& hotel, const GuestRegistry& guests)
{
    std::shared_ptr<Guest> guest = PickGuest(guests);
    if (!guest)
    {
        return;
    }
    std::cout << "  1 - в конкретный номер, 2 - в первый свободный\n";
    const int mode = ReadInt("Выбор: ");

    if (mode == 1)
    {
        const int roomNumber = ReadInt("Номер комнаты: ");
        hotel.CheckInGuestToRoom(guest, roomNumber);   // версия 1 перегрузки
    }
    else if (mode == 2)
    {
        hotel.CheckInGuestToRoom(guest);               // версия 2 перегрузки
    }
    else
    {
        std::cout << "Нет такого варианта, заселение не выполнено.\n";
    }
}

// Выставляет счёт гостю и проводит оплату
void IssueAndSettleBill(Hotel& hotel, const GuestRegistry& guests)
{
    std::shared_ptr<Guest> guest = PickGuest(guests);
    if (!guest)
    {
        return;
    }
    const int roomNumber = ReadInt("Номер комнаты: ");
    const int nights = ReadNonNegativeInt("Число ночей: ");

    // Выставление счёта: сумма запоминается в отеле и возвращается
    const Rubles bill = hotel.IssueBill(*guest, hotel.GetRoom(roomNumber), nights);
    std::cout << " Счёт выставлен: " << bill << "\n";

    std::cout << "  1 - оплатить сейчас, 0 - оставить неоплаченным\n";
    if (ReadInt("Выбор: ") != 1)
    {
        return;
    }

    const Payment payment = ReadPayment(bill);
    const Rubles debt = hotel.SettleBill(guest->GetName(), bill, payment);
    if (debt > Rubles{})
    {
        std::cout << " Непокрытый остаток " << debt
            << " записан в долг гостю " << guest->GetName() << "\n";
    }
    else
    {
        std::cout << " Счёт закрыт полностью, долга нет.\n";
    }
}

// Читает данные нового бронирования и запоминает его
void AddBookingInteractive(std::vector<Booking>& bookings)
{
    PrintTitle("Новое бронирование");
    const std::string guestName = ReadLine("Имя гостя: ");
    const int roomNumber = ReadInt("Число-номер комнаты (> 0): ");
    const double nightPrice = ReadPositiveDouble("Цена одной ночи (руб., разделитель - точка): ");
    std::unique_ptr<ICancellationPolicy> policy = ReadCancellationPolicy();

    // Бронирование владеет своим правилом отмены: владение переходит через std::move
    bookings.push_back(Booking{ guestName, roomNumber, nightPrice, std::move(policy) });
}

// Правило скидки для калькулятора, выбранное пользователем
void ChooseDiscountRule(DiscountCalculator& discount)
{
    PrintTitle("Правило скидки");
    std::cout << "  1 - без скидки\n"
        << "  2 - процент от счёта (ввести)\n"
        << "  3 - постоянный гость: " << LOYALTY_DISCOUNT_PERCENT << " %\n"
        << "  4 - промо: " << PROMO_DISCOUNT_PERCENT << " %, но не больше "
        << PROMO_DISCOUNT_CAP_RUBLES << " руб.\n"
        << "  5 - сотрудник: половина суммы счёта\n";

    switch (ReadInt("Выбор: "))
    {
    case 1:
        discount.SetRule([](Rubles) { return Rubles{}; });
        break;

    case 2:
    {
        const int percent = ReadNonNegativeInt("Процент скидки: ");
        // Процент захвачен по значению: лямбда с копией живёт в поле калькулятора
        discount.SetRule([percent](Rubles amount)
            {
                return amount * percent / TOTAL_PERCENTS;
            });
        break;
    }

    case 3:
        discount.SetRule([](Rubles amount)
            {
                return amount * LOYALTY_DISCOUNT_PERCENT / TOTAL_PERCENTS;
            });
        break;

    case 4:
    {
        // Потолок скидки захватывается по значению, чтобы «не повис»
        const Rubles promoCap{ PROMO_DISCOUNT_CAP_RUBLES };
        discount.SetRule([promoCap](Rubles amount)
            {
                return std::min(amount * PROMO_DISCOUNT_PERCENT / TOTAL_PERCENTS, promoCap);
            });
        break;
    }

    case 5:
        discount.SetRule([](Rubles amount)
            {
                return amount / STAFF_DISCOUNT_SHARE;
            });
        break;

    default:
        std::cout << "Нет такого правила, прежнее сохранено.\n";
        return;
    }
    std::cout << " Правило скидки обновлено.\n";
}

/*=============Разделы главного меню=============*/

// Номера: добавление, списки, сортировки, поиск
void RoomsMenu(Hotel& hotel)
{
    while (true)
    {
        PrintTitle("Номера");
        std::cout << "  1 - добавить номер\n"
            << "  2 - список свободных номеров\n"
            << "  3 - сортировка номеров по цене за ночь\n"
            << "  4 - сортировка номеров по числу-номеру\n"
            << "  5 - самый дешёвый и самый дорогой номер\n"
            << "  6 - подобрать свободный номер под бюджет\n"
            << "  7 - уборка номера\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                AddRoomInteractive(hotel);
                break;

            case 2:
                hotel.PrintAvailableRooms();
                break;

            case 3:
                hotel.SortRoomsByPrice();
                std::cout << "Цены после сортировки по возрастанию: ";
                for (const double price : hotel.CollectPrices())
                {
                    std::cout << price << " ";
                }
                std::cout << "\n";
                break;

            case 4:
                hotel.SortRoomsByNumber();
                std::cout << "Номера упорядочены по возрастанию чисел-номеров.\n";
                hotel.PrintAvailableRooms();
                break;

            case 5:
            {
                const BaseRoom* cheapest = hotel.FindCheapestRoom();
                const BaseRoom* dearest = hotel.FindDearestRoom();
                if (cheapest == nullptr)
                {
                    std::cout << "В отеле ещё нет номеров.\n";
                    break;
                }
                std::cout << "Самый дешёвый: номер " << cheapest->GetNumber()
                    << ", цена " << cheapest->GetPricePerNight() << " руб./ночь\n";
                std::cout << "Самый дорогой: номер " << dearest->GetNumber()
                    << ", цена " << dearest->GetPricePerNight() << " руб./ночь\n";
                break;
            }

            case 6:
            {
                const double budget = ReadDouble("Бюджет за ночь (руб., разделитель - точка): ");
                const BaseRoom* found = hotel.FindAvailableUnderPrice(budget);
                if (found == nullptr)
                {
                    std::cout << "Свободного номера не дороже " << budget << " руб. нет.\n";
                }
                else
                {
                    std::cout << "Подошёл номер " << found->GetNumber()
                        << ", цена " << found->GetPricePerNight() << " руб./ночь\n";
                }
                break;
            }

            case 7:
            {
                const int roomNumber = ReadInt("Номер комнаты: ");
                hotel.CleanRoom(roomNumber);
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Гости: регистрация, услуги, информация
void GuestsMenu(Hotel& hotel, GuestRegistry& guests)
{
    while (true)
    {
        PrintTitle("Гости и услуги");
        std::cout << "  1 - зарегистрировать гостя\n"
            << "  2 - список гостей\n"
            << "  3 - заказать услугу\n"
            << "  4 - отменить услугу по названию\n"
            << "  5 - отменить услугу по позиции\n"
            << "  6 - информация о госте\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                AddGuestInteractive(guests);
                break;

            case 2:
                if (guests.empty())
                {
                    std::cout << "Гостей пока нет.\n";
                    break;
                }
                PrintTitle("Гости отеля \"" + hotel.GetName() + "\"");
                for (const auto& [guestName, guest] : guests)   // обход map по алфавиту имён
                {
                    std::cout << "  " << guestName
                        << " (паспорт " << guest->GetPassport()
                        << ", услуг: " << guest->GetServicesCount() << ")\n";
                }
                break;

            case 3:
                RequestServiceInteractive(hotel, guests);
                break;

            case 4:
            {
                std::shared_ptr<Guest> guest = PickGuest(guests);
                if (!guest)
                {
                    break;
                }
                const std::string service = ReadLine("Название услуги: ");
                guest->CancelService(service);   // версия 1 перегрузки: по названию
                break;
            }

            case 5:
            {
                std::shared_ptr<Guest> guest = PickGuest(guests);
                if (!guest)
                {
                    break;
                }
                const int position = ReadNonNegativeInt("Позиция услуги в списке (с нуля): ");
                guest->CancelService(position);   // версия 2 перегрузки: по позиции
                break;
            }

            case 6:
            {
                std::shared_ptr<Guest> guest = PickGuest(guests);
                if (!guest)
                {
                    break;
                }
                guest->PrintInfo();
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Заселение и выселение, уборка номеров
void StayMenu(Hotel& hotel, const GuestRegistry& guests)
{
    while (true)
    {
        PrintTitle("Заселение и выселение");
        std::cout << "  1 - заселить гостя\n"
            << "  2 - выселить гостя из номера\n"
            << "  3 - уборка номера\n"
            << "  4 - есть ли номера, ожидающие уборки\n"
            << "  5 - информация о номере\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                CheckInInteractive(hotel, guests);
                break;

            case 2:
            {
                const int roomNumber = ReadInt("Номер комнаты: ");
                hotel.CheckOutFromRoom(roomNumber);
                break;
            }

            case 3:
            {
                const int roomNumber = ReadInt("Номер комнаты: ");
                hotel.CleanRoom(roomNumber);
                break;
            }

            case 4:
                std::cout << "Номера, ожидающие уборки: "
                    << (hotel.HasRoomsNeedingCleaning() ? "есть" : "нет") << "\n";
                break;

            case 5:
            {
                const int roomNumber = ReadInt("Номер комнаты: ");
                hotel.GetRoom(roomNumber).PrintInfo();
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Очередь ожидания
void WaitlistMenu(Hotel& hotel)
{
    while (true)
    {
        PrintTitle("Очередь ожидания");
        std::cout << "  1 - поставить гостя в очередь\n"
            << "  2 - убрать гостя из очереди\n"
            << "  3 - стоит ли гость в очереди\n"
            << "  4 - печать очереди\n"
            << "  5 - упорядочить очередь по алфавиту\n"
            << "  6 - сколько гостей в очереди\n"
            << "  7 - снять копию очереди\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                hotel.AddToWaitlist(ReadLine("Имя гостя: "));
                break;

            case 2:
            {
                const std::string name = ReadLine("Имя гостя: ");
                if (!hotel.RemoveFromWaitlist(name))
                {
                    std::cout << "Гостя \"" << name << "\" в очереди нет.\n";
                }
                break;
            }

            case 3:
            {
                const std::string name = ReadLine("Имя гостя: ");
                std::cout << "Гость \"" << name << "\" "
                    << (hotel.IsInWaitlist(name) ? "стоит" : "не стоит")
                    << " в очереди.\n";
                break;
            }

            case 4:
                hotel.PrintWaitlist();
                break;

            case 5:
                hotel.SortWaitlist();
                std::cout << "Очередь упорядочена по алфавиту.\n";
                hotel.PrintWaitlist();
                break;

            case 6:
                std::cout << "В очереди гостей: " << hotel.WaitlistSize() << "\n";
                break;

            case 7:
            {
                const std::vector<std::string> archive = hotel.ArchiveWaitlist();
                std::cout << "Снимок очереди: ";
                for (const std::string& name : archive)
                {
                    std::cout << name << " ";
                }
                std::cout << "\n";
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Долги гостей
void DebtsMenu(Hotel& hotel)
{
    while (true)
    {
        PrintTitle("Долги гостей");
        std::cout << "  1 - начислить долг\n"
            << "  2 - погасить долг (частично или полностью)\n"
            << "  3 - долг конкретного гостя\n"
            << "  4 - печать всех долгов и общей суммы\n"
            << "  5 - убрать погашенные записи\n"
            << "  6 - порог должника и должники сверх порога\n"
            << "  7 - должники с долгом больше заданной суммы\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
            {
                const std::string name = ReadLine("Имя гостя: ");
                const Rubles amount = ReadRubles("Сумма долга");
                hotel.AddDebt(name, amount);
                std::cout << " Долг гостя " << name << ": " << hotel.DebtOf(name) << "\n";
                break;
            }

            case 2:
            {
                const std::string name = ReadLine("Имя гостя: ");
                const Rubles amount = ReadRubles("Сумма платежа");
                hotel.PayDebt(name, amount);
                std::cout << " Остаток долга " << name << ": " << hotel.DebtOf(name) << "\n";
                break;
            }

            case 3:
            {
                const std::string name = ReadLine("Имя гостя: ");
                std::cout << " Долг гостя " << name << ": " << hotel.DebtOf(name) << "\n";
                break;
            }

            case 4:
                hotel.PrintDebts();
                std::cout << "Всего долгов: " << hotel.TotalDebt() << "\n";
                break;

            case 5:
                std::cout << "Убрано погашенных записей: " << hotel.ClearPaidDebts() << "\n";
                break;

            case 6:
            {
                std::cout << "Текущий порог должника: " << hotel.GetDebtLimit() << "\n";
                hotel.SetDebtLimit(ReadRubles("Новый порог"));
                std::cout << "Должников свыше порога: " << hotel.CountDebtorsOverLimit() << "\n";
                break;
            }

            case 7:
            {
                const Rubles limit = ReadRubles("Минимальная сумма долга");
                const std::vector<std::string> names = hotel.CollectDebtorNames(limit);
                if (names.empty())
                {
                    std::cout << "Таких должников нет.\n";
                    break;
                }
                std::cout << "Должники с долгом больше " << limit << ": ";
                for (const std::string& name : names)
                {
                    std::cout << name << " ";
                }
                std::cout << "\n";
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Прайс-лист, счета, оплата
void BillingMenu(Hotel& hotel, const GuestRegistry& guests)
{
    while (true)
    {
        PrintTitle("Счета и оплата");
        std::cout << "  1 - прайс-лист услуг\n"
            << "  2 - напечатать счёт (без выставления)\n"
            << "  3 - выставить счёт и принять оплату\n"
            << "  4 - выставленные счета и их сумма\n"
            << "  5 - журнал оплат и поиск оплаты картой\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                hotel.PrintPriceList();
                break;

            case 2:
            {
                std::shared_ptr<Guest> guest = PickGuest(guests);
                if (!guest)
                {
                    break;
                }
                const int roomNumber = ReadInt("Номер комнаты: ");
                const int nights = ReadNonNegativeInt("Число ночей: ");
                hotel.PrintBill(*guest, hotel.GetRoom(roomNumber), nights);
                break;
            }

            case 3:
                IssueAndSettleBill(hotel, guests);
                break;

            case 4:
                hotel.SortBills();
                std::cout << "Счета по возрастанию: ";
                for (const Rubles bill : hotel.GetBills())   // span на вектор счетов
                {
                    std::cout << bill << " ";
                }
                std::cout << "\nВсего выставлено счетов на сумму: " << hotel.TotalBills() << "\n";
                break;

            case 5:
            {
                hotel.PrintPayments();
                std::cout << "Принято денег (списание не считается): " << hotel.TotalPaid() << "\n";

                CardPayment card{};
                if (hotel.FindCardPayment(card))
                {
                    std::cout << "Первая оплата картой: *" << card.lastDigits << "\n";
                }
                else
                {
                    std::cout << "Оплат картой не было.\n";
                }
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Бронирования и правила отмены
void BookingMenu(std::vector<Booking>& bookings)
{
    while (true)
    {
        PrintTitle("Бронирование");
        std::cout << "  1 - создать бронирование\n"
            << "  2 - список бронирований\n"
            << "  3 - штраф за отмену бронирования\n"
            << "  4 - сменить правило отмены\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                AddBookingInteractive(bookings);
                break;

            case 2:
                PrintBookings(bookings);
                break;

            case 3:
            {
                Booking* booking =
                    FindBookingOrNull(bookings, ReadNonNegativeInt("Номер брони в списке: "));
                if (!booking)
                {
                    break;
                }
                const int hours = ReadNonNegativeInt("За сколько часов до заезда отменяем: ");
                std::cout << " Штраф за отмену: " << booking->CancellationPenalty(hours) << " руб.\n";
                break;
            }

            case 4:
            {
                Booking* booking =
                    FindBookingOrNull(bookings, ReadNonNegativeInt("Номер брони в списке: "));
                if (!booking)
                {
                    break;
                }
                // Владение новым правилом переходит к брони, старое уничтожается
                booking->SetPolicy(ReadCancellationPolicy());
                std::cout << " Правило отмены заменено.\n";
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Калькулятор скидок
void DiscountMenu(DiscountCalculator& discount)
{
    while (true)
    {
        PrintTitle("Скидки");
        std::cout << "  1 - выбрать правило скидки\n"
            << "  2 - посчитать скидку для суммы счёта\n"
            << "  0 - назад\n";

        const int choice = ReadInt("Выбор: ");
        try
        {
            switch (choice)
            {
            case 1:
                ChooseDiscountRule(discount);
                break;

            case 2:
            {
                const Rubles bill = ReadRubles("Сумма счёта");
                std::cout << " Скидка: " << discount.DiscountFor(bill)
                    << ", к оплате: " << discount.TotalFor(bill) << "\n";
                break;
            }

            case 0:
                return;

            default:
                std::cout << "Нет такого пункта меню.\n";
                break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
}

// Сводная статистика по отелю
void StatsMenu(Hotel& hotel, const GuestRegistry& guests)
{
    PrintTitle("Статистика отеля \"" + hotel.GetName() + "\"");

    const int total = hotel.GetRoomCount();
    const int available = hotel.CountAvailable();
    std::cout << "  Номеров всего: " << total << ", свободно: " << available << "\n";

    // Шаблонная функция Percent: доля свободных номеров в процентах.
    // Деление на ноль (номеров нет) - обычная ситуация, перехватывается
    try
    {
        std::cout << "  Доля свободных номеров: " << Percent(available, total) << " %\n";
    }
    catch (const std::invalid_argument&)
    {
        std::cout << "  Доля свободных номеров: номеров нет, процент не считается\n";
    }

    std::cout << "  Гостей зарегистрировано: " << guests.size() << "\n";
    std::cout << "  Гостей в очереди ожидания: " << hotel.WaitlistSize() << "\n";
    std::cout << "  Сумма долгов гостей: " << hotel.TotalDebt() << "\n";
    std::cout << "  Сумма выставленных счетов: " << hotel.TotalBills() << "\n";
    std::cout << "  Принято денег оплатами: " << hotel.TotalPaid() << "\n";
    std::cout << "  Номеров создано за работу программы: " << BaseRoom::GetUsedRooms() << "\n";
}

/*=============Главный цикл и наполнение=============*/

// Наполняет отель демонстрационными номерами при запуске
void SeedDemoRooms(Hotel& hotel)
{
    hotel.AddRoom(std::make_unique<EconomyRoom>(DEMO_ECONOMY_NUMBER, DEMO_ECONOMY_PRICE));
    hotel.AddRoom(std::make_unique<EconomyRoom>(DEMO_ECONOMY_SECOND_NUMBER, DEMO_ECONOMY_SECOND_PRICE));
    hotel.AddRoom(std::make_unique<StandardRoom>(DEMO_STANDARD_NUMBER, DEMO_STANDARD_PRICE));
    hotel.AddRoom(std::make_unique<LuxuryRoom>(DEMO_LUXURY_NUMBER, DEMO_LUXURY_PRICE));
}

// Основной цикл: печать меню и вызов выбранного раздела до команды «выход»
void Run(Hotel& hotel, GuestRegistry& guests, std::vector<Booking>& bookings,
    DiscountCalculator& discount)
{
    PrintTitle("Приложение \"Мини-гостиница\", отель \"" + hotel.GetName() + "\"");

    while (true)
    {
        std::cout << "\n=== ГЛАВНОЕ МЕНЮ ===\n"
            << "  " << MENU_ROOMS << " - номера\n"
            << "  " << MENU_GUESTS << " - гости и услуги\n"
            << "  " << MENU_STAY << " - заселение и выселение\n"
            << "  " << MENU_WAITLIST << " - очередь ожидания\n"
            << "  " << MENU_DEBTS << " - долги гостей\n"
            << "  " << MENU_BILLING << " - счета и оплата\n"
            << "  " << MENU_BOOKING << " - бронирование\n"
            << "  " << MENU_DISCOUNT << " - скидки\n"
            << "  " << MENU_STATS << " - статистика\n"
            << "  " << MENU_EXIT << " - выход\n";

        const int choice = ReadInt("Выбор: ");
        if (choice == MENU_EXIT)
        {
            break;
        }

        // Исключения предметной области не завершают приложение:
        // печатается сообщение, и пользователь возвращается в меню
        try
        {
            switch (choice)
            {
            case MENU_ROOMS: RoomsMenu(hotel); break;
            case MENU_GUESTS: GuestsMenu(hotel, guests); break;
            case MENU_STAY: StayMenu(hotel, guests); break;
            case MENU_WAITLIST: WaitlistMenu(hotel); break;
            case MENU_DEBTS: DebtsMenu(hotel); break;
            case MENU_BILLING: BillingMenu(hotel, guests); break;
            case MENU_BOOKING: BookingMenu(bookings); break;
            case MENU_DISCOUNT: DiscountMenu(discount); break;
            case MENU_STATS: StatsMenu(hotel, guests); break;
            default: std::cout << "Нет такого пункта меню.\n"; break;
            }
        }
        catch (const std::exception& error)
        {
            std::cout << "Ошибка: " << error.what() << "\n";
        }
    }
    std::cout << "Работа приложения завершена. Всего доброго!\n";
}

/*=============Точка входа=============*/

// Приложение «Мини-гостиница»: точка входа.
// Создаёт отель и остальные данные приложения, наполняет отель демонстрационными
// номерами и передаёт управление главному меню до выбора пункта «выход»
int main()
{
    system("chcp 1251 > nul < nul");
    std::setlocale(LC_ALL, "Russian");   // локаль для строковых функций

    try
    {
        Hotel hotel{ DEMO_HOTEL_NAME };                          // отель, с которым работает приложение
        GuestRegistry guests{};                                  // гости приложения по имени
        std::vector<Booking> bookings{};                         // брони; каждая владеет правилом отмены
        DiscountCalculator discount{ [](Rubles) { return Rubles{}; } };   // по умолчанию скидки нет

        SeedDemoRooms(hotel);
        Run(hotel, guests, bookings, discount);
    }
    catch (const std::exception& error)
    {
        // Сюда попадают только ошибки создания данных (например, InvalidHotelData):
        // все исключения внутри меню перехватываются в Run
        std::cout << "Не удалось запустить приложение: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
