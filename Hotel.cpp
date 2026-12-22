#include "Hotel.hpp"

#include "DomainExceptions.hpp"

#include "HotelMath.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <variant>

// Конструктор по умолчанию
Hotel::Hotel()
    : m_name{ "Без названия" }
{}

// Конструктор с параметрами

Hotel::Hotel(const std::string& name)
    : m_name{ name }
{
    if (name.empty())
    {
        throw InvalidHotelData{};
    }
}
// Глубокая копия номеров: vector<unique_ptr> нельзя скопировать, поэтому каждый номер
// клонируется через виртуальный Clone(). Ручного цикла нет — std::ranges::transform
std::vector<std::unique_ptr<BaseRoom>> Hotel::CloneRooms(
    const std::vector<std::unique_ptr<BaseRoom>>& rooms)
{
    std::vector<std::unique_ptr<BaseRoom>> copy;
    std::ranges::transform
    (rooms, std::back_inserter(copy),[](const std::unique_ptr<BaseRoom>& room)
        {
            return room->Clone();   // виртуальный метод: копия настоящего типа номера
        }
    );
    return copy;
}

// Копирующий конструктор: копируются номера (Clone) и все остальные поля.
Hotel::Hotel(const Hotel& other)
    : m_name{ other.m_name }
    , m_rooms{ CloneRooms(other.m_rooms) }
    , m_waitlist{ other.m_waitlist }
    , m_debts{ other.m_debts }
    , m_bills{ other.m_bills }
    , m_payments{ other.m_payments }
    , m_debtLimit{ other.m_debtLimit }
{}

// Присваивание через копию: если клонирование бросит исключение, this останется прежним
// (строгая гарантия), а перемещение не бросает
Hotel& Hotel::operator=(const Hotel& other)
{
    if (this != &other)
    {
        Hotel copy{ other };
        *this = std::move(copy);
    }
    return *this;
}

/*=============Номера================*/

// Вспомогательный метод: поиск номера, nullptr если не найден
BaseRoom* Hotel::FindRoomOrNull(int roomNumber) const
{
    // лр7: std::find_if вместо ручного цикла. Лямбда захватывает roomNumber по значению
    const auto found = std::ranges::find_if
    (m_rooms,[roomNumber](const std::unique_ptr<BaseRoom>& room)
        {
            return room->GetNumber() == roomNumber;
        }
    );
    return found == m_rooms.end() ? nullptr : found->get();
}

// Вспомогательный метод: есть ли номер с таким числом
bool Hotel::RoomExists(int roomNumber) const
{
    return FindRoomOrNull(roomNumber) != nullptr;
}

// Вспомогательный метод: поиск номера или исключение
BaseRoom& Hotel::FindRoom(int roomNumber)
{
    if (BaseRoom* room = FindRoomOrNull(roomNumber))
    {
        return *room;
    }
    throw RoomNotFound{ roomNumber };
}

/*=============Номерной фонд================*/

/// Добавление номера
void Hotel::AddRoom(std::unique_ptr<BaseRoom> room)
{
    if (!room)
    {
        throw std::invalid_argument("нельзя добавить в отель пустой номер");
    }
    const int roomNumber = room->GetNumber();   // запоминаем до std::move: потом room пуст
    if (RoomExists(roomNumber))
    {
        throw DuplicateRoom{ roomNumber };
    }

    m_rooms.push_back(std::move(room));
    std::cout << " Номер " << roomNumber << " добавлен в отель \"" << m_name << "\".\n";
}

// Печать свободных номеров
void Hotel::PrintAvailableRooms() const
{
    std::cout << "=== Свободные номера в отеле \"" << m_name << "\" ===\n";

    // Любой свободный есть? Если нет - печатать нечего
    const auto isAvailable = [](const std::unique_ptr<BaseRoom>& room) 
        { return room->IsAvailable();};
    if (!std::ranges::any_of(m_rooms, isAvailable))
    {
        std::cout << "Свободных номеров нет.\n";
    }

    // Представление: номера отбираются при обходе, ничего не копируется.
    // operator<< (лр 6) через ссылку на BaseRoom печатает описание настоящего типа
    for (const auto& room : m_rooms | std::views::filter(isAvailable))
    {
        std::cout << "  " << *room << "\n";
    }
    std::cout << "=========================================\n";
}

// версия 1 перегрузки: заселение в номер с заданным числом
void Hotel::CheckInGuestToRoom(std::shared_ptr<Guest> guest, int roomNumber)
{
    // Если номера нет - FindRoom бросит RoomNotFound; исключения CheckIn летят дальше
    FindRoom(roomNumber).CheckIn(guest);
}

// версия 2 перегрузки: номер не задан - берётся первый свободный
void Hotel::CheckInGuestToRoom(std::shared_ptr<Guest> guest)
{
    const auto found = std::ranges::find_if(m_rooms,
        [](const std::unique_ptr<BaseRoom>& room) { return room->IsAvailable(); });
    if (found == m_rooms.end())
    {
        // Заселить некуда: нарушение правила, а не обычный результат поиска
        throw NoAvailableRoom{ m_name };
    }
    (*found)->CheckIn(guest);   // итератор используется сразу, пока вектор не менялся
}

// Выселение гостя
void Hotel::CheckOutFromRoom(int roomNumber)
{
    FindRoom(roomNumber).CheckOut();
}

// Уборка номера: номер снова готов к заселению
void Hotel::CleanRoom(int roomNumber)
{
    FindRoom(roomNumber).MarkCleaned();   // исключения CheckOut/MarkCleaned летят дальше
}

// Доступ к номеру только для чтения
const BaseRoom& Hotel::GetRoom(int roomNumber) const
{
    if (const BaseRoom* room = FindRoomOrNull(roomNumber))
    {
        return *room;
    }
    throw RoomNotFound{ roomNumber };
}

int Hotel::CountAvailable() const
{
    // лр7: count_if вместо ручного счётчика
    return static_cast<int>(std::ranges::count_if
    (m_rooms,[](const std::unique_ptr<BaseRoom>& room) 
        { return room->IsAvailable(); }
    )
        );
}

void Hotel::SortRoomsByPrice()
{
    // Правило сравнения отвечает на вопрос «левый строго меньше правого?»: знак <, а не <=
    std::ranges::sort
    (m_rooms, [](const std::unique_ptr<BaseRoom>& left, const std::unique_ptr<BaseRoom>& right)
        { return left->GetPricePerNight() < right->GetPricePerNight();}
    );
}

void Hotel::SortRoomsByNumber()
{
    std::ranges::sort
    (m_rooms, [](const std::unique_ptr<BaseRoom>& left, const std::unique_ptr<BaseRoom>& right)
        { return *left < *right;} 
    );
}

const BaseRoom* Hotel::FindCheapestRoom() const
{
    const auto found = std::ranges::min_element
    (m_rooms,[](const std::unique_ptr<BaseRoom>& left, const std::unique_ptr<BaseRoom>& right)
        { return left->GetPricePerNight() < right->GetPricePerNight();}
    );

    return found == m_rooms.end() ? nullptr : found->get();
}

const BaseRoom* Hotel::FindDearestRoom() const
{
    // Вместо правила сравнения - проекция: по какому полю сравнивать (пустое {} - обычное <)
    const auto found = std::ranges::max_element
    (m_rooms, {}, [](const std::unique_ptr<BaseRoom>& room) 
        { return room->GetPricePerNight(); }
    );

    return found == m_rooms.end() ? nullptr : found->get();
}

const BaseRoom* Hotel::FindAvailableUnderPrice(double budget) const
{
    // budget захвачен по значению: лямбда использует копию на момент создания
    const auto found = std::ranges::find_if
    (m_rooms, [budget](const std::unique_ptr<BaseRoom>& room)
        { return room->IsAvailable() && room->GetPricePerNight() <= budget;}
    );

    return found == m_rooms.end() ? nullptr : found->get();
}

std::vector<const BaseRoom*> Hotel::CollectAvailableRooms() const
{
    std::vector<const BaseRoom*> selection;

    const auto pointers = m_rooms
        | std::views::transform 
            ([](const std::unique_ptr<BaseRoom>& room) { return room.get(); });

    // copy_if копирует обычные указатели: unique_ptr не копируется
    std::ranges::copy_if
    (pointers, std::back_inserter(selection), [](const BaseRoom* room) 
        { return room->IsAvailable(); }
    );
    return selection;
}

std::vector<double> Hotel::CollectPrices() const
{
    std::vector<double> prices;

    std::ranges::transform
    (m_rooms, std::back_inserter(prices), [](const std::unique_ptr<BaseRoom>& room) 
        { return room->GetPricePerNight(); }
    );

    return prices;
}

bool Hotel::HasRoomsNeedingCleaning() const
{
    return std::ranges::any_of
    (m_rooms, [](const std::unique_ptr<BaseRoom>& room)
        { return room->GetStatus() == "Требуется уборка";}
    );
}

/*=============лр7: очередь ожидания (std::list)================*/

void Hotel::AddToWaitlist(std::string_view guestName)
{
    if (guestName.empty())
    {
        throw std::invalid_argument("имя гостя в очереди не может быть пустым");
    }
    m_waitlist.push_back(std::string{ guestName });   // в конец очереди
    std::cout << " Гость " << guestName << " поставлен в очередь отеля \"" << m_name << "\".\n";
}

bool Hotel::RemoveFromWaitlist(std::string_view guestName)
{
    // std::erase = remove + erase одной функцией; возвращает число удалённых
    const auto removed = std::erase(m_waitlist, std::string{ guestName });
    if (removed > 0)
    {
        std::cout << " Гость " << guestName << " удалён из очереди.\n";
    }
    return removed > 0;
}

bool Hotel::IsInWaitlist(std::string_view guestName) const
{
    // std::find ищет элемент, равный заданному (через operator==), в отличие от find_if с условием
    return std::ranges::find(m_waitlist, std::string{ guestName }) != m_waitlist.end();
}

void Hotel::PrintWaitlist() const
{
    std::cout << "=== Очередь ожидания в отеле \"" << m_name << "\" ===\n";
    if (m_waitlist.empty())
    {
        std::cout << "Очередь пуста.\n";
    }
    for (const std::string& guestName : m_waitlist)
    {
        std::cout << "  " << guestName << "\n";
    }
    std::cout << "=========================================\n";
}

int Hotel::WaitlistSize() const
{
    return static_cast<int>(m_waitlist.size());
}

void Hotel::SortWaitlist()
{
    m_waitlist.sort();
}

std::vector<std::string> Hotel::ArchiveWaitlist() const
{
    std::vector<std::string> archive;

    std::ranges::copy(m_waitlist, std::back_inserter(archive));
    return archive;
}

/*=============Долги гостей================*/

void Hotel::AddDebt(std::string_view guestName, Rubles amount)
{
    if (guestName.empty())
    {
        throw std::invalid_argument("имя должника не может быть пустым");
    }
    // operator[] у map создаёт запись, если ключа нет (Rubles{} = 0), затем прибавляет сумму
    m_debts[std::string{ guestName }] += amount;
}

void Hotel::PayDebt(std::string_view guestName, Rubles amount)
{
    const auto found = m_debts.find(std::string{ guestName });
    if (found == m_debts.end())
    {
        throw std::invalid_argument("у гостя " + std::string{ guestName } + " нет долга");
    }
    // Проверка до изменения: при ошибке долг остаётся прежним
    if (amount > found->second)
    {
        throw std::invalid_argument("сумма платежа больше долга гостя " + std::string{ guestName });
    }
    found->second = found->second - amount;   // итератор используется сразу, map не менялся
}

Rubles Hotel::DebtOf(std::string_view guestName) const
{
    // find, а не operator[]: чтение не должно создавать запись
    const auto found = m_debts.find(std::string{ guestName });
    return found == m_debts.end() ? Rubles{} : found->second;
}

Rubles Hotel::TotalDebt() const
{
    // Обход map с суммированием. Подходящего алгоритма суммирования в списке лр7 нет,
    // поэтому обычный for — как в Total из памятки (§1.4)
    Rubles sum{};
    for (const auto& entry : m_debts)
    {
        sum += entry.second;
    }
    return sum;
}

void Hotel::PrintDebts() const
{
    std::cout << "=== Долги гостей отеля \"" << m_name << "\" ===\n";
    if (m_debts.empty())
    {
        std::cout << "Долгов нет.\n";
    }
    for (const auto& [guestName, debt] : m_debts)   // структурное связывание; обход по алфавиту
    {
        std::cout << "  " << guestName << ": " << debt << "\n";
    }
    std::cout << "=========================================\n";
}

int Hotel::ClearPaidDebts()
{
    return static_cast<int>(std::erase_if
    (m_debts, [](const auto& entry) 
        { return entry.second == Rubles{}; }
    )
        );
}

int Hotel::CountDebtorsOverLimit() const
{
    // [this] захватывает указатель на текущий отель: лямбда читает его поле m_debtLimit.
    // Лямбда живёт только внутри этого вызова, то есть не дольше объекта
    return static_cast<int>
        (std::ranges::count_if (m_debts,[this](const auto& entry)
        { return entry.second > m_debtLimit;})   // this->m_debtLimit
        );
}

void Hotel::SetDebtLimit(Rubles limit)
{
    m_debtLimit = limit;
}

Rubles Hotel::GetDebtLimit() const
{
    return m_debtLimit;
}

std::vector<std::string> Hotel::CollectDebtorNames(Rubles limit) const
{
    // limit захвачен по значению. Представление ленивое: фильтр и преобразование
    // выполняются во время копирования в вектор
    auto debtors = m_debts
        // first — ключ, second — значение контейнера map
        | std::views::filter([limit](const auto& entry) { return entry.second > limit; })
        | std::views::transform([](const auto& entry) { return entry.first; });

    std::vector<std::string> names;
    std::ranges::copy(debtors, std::back_inserter(names));
    return names;
}

/*=============Прайс-лист, счета, оплата=============*/

void Hotel::PrintPriceList() const
{
    std::cout << "=== Прайс-лист услуг отеля \"" << m_name << "\" ===\n";
    for (const ServicePrice& entry : SERVICE_PRICES)
    {
        std::cout << "  " << entry.name << ": " << entry.price << "\n";
    }
    std::cout << "=========================================\n";
}

double Hotel::BaseServicePrice(std::string_view serviceName)
{
    const auto found = std::ranges::find_if(SERVICE_PRICES,
        [serviceName](const ServicePrice& entry) { return entry.name == serviceName; });
    if (found == SERVICE_PRICES.end())
    {
        throw UnknownService{ serviceName };
    }
    return found->price;
}

double Hotel::PriceUnderTariff(const IIncludedServices& tariff, std::string_view serviceName)
{
    if (tariff.IncludesService(serviceName))
    {
        return 0.0;
    }
    return BaseServicePrice(serviceName);
}

double Hotel::ServicePriceFor(const BaseRoom& room, std::string_view serviceName) const
{
    if (const auto* tariff = dynamic_cast<const IIncludedServices*>(&room))
    {
        return PriceUnderTariff(*tariff, serviceName);
    }
    return BaseServicePrice(serviceName);
}

double Hotel::FormBill(const Guest& guest, const BaseRoom& room, int nights) const
{
    // Стоимость проживания - начальное значение суммы (виртуальный CalculateCost, лр 5)
    double sum = room.CalculateCost(nights);
    // Обход вектора услуг гостя: суммирования в списке алгоритмов лр7 нет
    for (const std::string& service : guest.GetServices())
    {
        sum += ServicePriceFor(room, service);
    }
    return sum;
}

double Hotel::FormBill(const Guest& guest, int roomNumber, int nights) const
{
    return FormBill(guest, GetRoom(roomNumber), nights);
}

void Hotel::PrintBill(const Guest& guest, const BaseRoom& room, int nights) const
{
    // Итог считается до печати: если счёт сформировать нельзя, на экране не останется обрывка
    const double total = FormBill(guest, room, nights);

    std::cout << "--- Счёт: номер " << room.GetNumber() << ", " << nights << " ноч. ---\n";
    std::cout << "  Проживание: " << room.CalculateCost(nights) << "\n";
    for (const std::string& service : guest.GetServices())
    {
        std::cout << "  " << service << ": " << ServicePriceFor(room, service) << "\n";
    }
    std::cout << "  Итого: " << total << "\n";
}

void Hotel::PrintPaidServices(const Guest& guest, const BaseRoom& room) const
{
    // Лямбда захватывает this (для ServicePriceFor) и room по ссылке. Представление смотрит
    // на вектор услуг гостя и используется сразу, пока гость не менялся
    auto paid = guest.GetServices()
        | std::views::filter([this, &room](const std::string& service)
            {
                return ServicePriceFor(room, service) > 0.0;
            });

    std::cout << "=== Услуги гостя " << guest.GetName()
                << ", не входящие в тариф номера " << room.GetNumber() << " ===\n";

    for (const std::string& service : paid)
    {
        std::cout << "  " << service << ": " << ServicePriceFor(room, service) << "\n";
    }
    std::cout << "=========================================\n";
}

Rubles Hotel::IssueBill(const Guest& guest, const BaseRoom& room, int nights)
{
    // Цены в проекте double (лр 2-5), деньги - Rubles (лр 6): FromAmount округляет до копеек
    const Rubles bill = Rubles::FromAmount(FormBill(guest, room, nights));
    m_bills.push_back(bill);
    return bill;
}

Rubles Hotel::TotalBills() const
{
    return Total(m_bills);   // span создаётся из вектора неявно
}

void Hotel::SortBills()
{
    std::ranges::sort(m_bills);   // без правила сравнения sort использует operator<=> у Rubles
}

std::span<const Rubles> Hotel::GetBills() const
{
    return m_bills;
}

void Hotel::AddPayment(Payment payment)
{
    m_payments.push_back(std::move(payment));
}

void Hotel::PrintPayments() const
{
    std::cout << "=== Оплаты счетов в отеле \"" << m_name << "\" ===\n";
    if (m_payments.empty())
    {
        std::cout << "Оплат нет.\n";
    }

    for (const Payment& payment : m_payments)
    {
        // Overloaded собирает три лямбды в один объект: visit выбирает лямбду по типу,
        // который сейчас хранится в variant
        std::visit(Overloaded{
            [](const CashPayment& cash)
            {
                std::cout << "  наличными " << cash.amount
                          << ", внесено " << cash.given
                          << ", сдача " << (cash.given - cash.amount) << "\n";
            },
            [](const CardPayment& card)
            {
                std::cout << "  картой *" << card.lastDigits << " " << card.amount << "\n";
            },
            [](const WriteOff& writeOff)
            {
                std::cout << "  списан: " << writeOff.reason << "\n";
            },
            }, payment);
    }
    std::cout << "=========================================\n";
}

Rubles Hotel::TotalPaid() const
{
    Rubles paid{};
    for (const Payment& payment : m_payments)
    {
        // Обобщённая лямбда (auto): одна лямбда обрабатывает все варианты.
        // if constexpr с requires проверяет при компиляции, есть ли у типа поле amount.
        // У списания поля нет — ветка для него просто не создаётся, сумма не меняется
        std::visit([&paid](const auto& concrete)
            {
                if constexpr (requires { concrete.amount; })
                {
                    paid += concrete.amount;
                }
            }, payment);
    }
    return paid;
}

bool Hotel::FindCardPayment(CardPayment& result) const
{
    // get_if даёт указатель или nullptr — так проверяется, какой вариант лежит в variant
    const auto found = std::ranges::find_if(m_payments,
        [](const Payment& payment)
        {
            return std::get_if<CardPayment>(&payment) != nullptr;
        });
    if (found == m_payments.end())
    {
        return false;   // оплат картой не было — обычный результат поиска
    }
    // Тип уже проверен, поэтому std::get безопасен. Копия, а не ссылка на элемент вектора
    result = std::get<CardPayment>(*found);
    return true;
}

Rubles Hotel::SettleBill(std::string_view guestName, Rubles bill, Payment payment)
{
    // Сколько счёта покрывает оплата - по одной лямбде на каждый вариант. Все лямбды
    // возвращают Rubles: этого требует visit. [&bill] - захват по ссылке, лямбда не живёт
    // дольше этой функции
    const Rubles covered = std::visit(Overloaded{
        [](const CashPayment& cash)
        {
            if (cash.given < cash.amount)
            {
                throw std::invalid_argument{ "наличных внесено меньше, чем к оплате" };
            }
            return cash.amount;
        },

        [](const CardPayment& card) { return card.amount; },

        [&bill](const WriteOff&) { return bill; },   // списание закрывает счёт целиком

        }, payment);

    // Всё, что могло бросить исключение, уже выполнено: дальше состояние отеля меняется
    const Rubles debt = bill - std::min(covered, bill);
    if (debt > Rubles{})
    {
        AddDebt(guestName, debt);
    }
    AddPayment(std::move(payment));
    return debt;
}


/*=============Геттеры================*/

std::string Hotel::GetName() const
{
    return m_name;
}

int Hotel::GetRoomCount() const
{
    return static_cast<int>(m_rooms.size());
}
