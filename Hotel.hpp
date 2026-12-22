#pragma once

#include "BaseRoom.hpp"

#include "IIncludedServices.hpp"

#include "Payment.hpp"

#include "Rubles.hpp"

#include <array>
#include <list>
#include <map>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// Гостиница: владеет номерами и формирует счёт гостя.
class Hotel {
private:

    // Одна строка прайс-листа услуг
    struct ServicePrice
    {
        std::string_view name;
        double price;
    };

    std::string m_name; // Название отеля
    
    // лр7: vector вместо ручного массива с ResizeArray
    // Номера добавляются в конец и читаются по номеру или обходом: это быстрые операции вектора.
    // В контейнере лежат unique_ptr<BaseRoom>, а не сами номера: BaseRoom абстрактный, а хранение
    // по значению дало бы срезку. Так в одном векторе живут и EconomyRoom, и StandardRoom,
    // и LuxuryRoom, а вектор владеет ими
    std::vector<std::unique_ptr<BaseRoom>> m_rooms;

    // лр7: очередь ожидания гостей. Список выбран потому, что гость может уйти
    // из середины очереди: удаление в списке не сдвигает остальные элементы
    // и не портит ссылки на них
    std::list<std::string> m_waitlist;

    // лр7: map - долги по фамилии гостя. Нужен быстрый поиск и изменение по ключу
    // (m_debts[name] += сумма), обход идёт по алфавиту фамилий.
    std::map<std::string, Rubles> m_debts;

    // лр7: vector - выставленные счета: добавление в конец и сортировка по сумме
    std::vector<Rubles> m_bills;

    // лр7: vector из variant - журнал оплат; у каждого способа оплаты свои данные
    std::vector<Payment> m_payments;

    // Порог долга по умолчанию, рублей: выше него гость считается должником
    // (см. CountDebtorsOverLimit)
    static constexpr long long DEFAULT_DEBT_LIMIT_RUBLES = 1000;

    // Порог долга, выше которого гость считается должником (см. CountDebtorsOverLimit)
    Rubles m_debtLimit{ DEFAULT_DEBT_LIMIT_RUBLES };

    // лр7: array - прайс-лист услуг: размер известен при компиляции и не меняется,
    // нужен только доступ и поиск. Услуг ровно четыре, поэтому array, а не vector
    static constexpr std::array<ServicePrice, 4> SERVICE_PRICES{ {
        { "Завтрак",   300.0 },
        { "Парковка",  200.0 },
        { "Прачечная", 500.0 },
        { "Такси",     700.0 }
    } };

    // Глубокая копия номеров: vector<unique_ptr> нельзя скопировать, поэтому каждый номер
    // клонируется через виртуальный Clone() (std::transform, ручного цикла нет)
    [[nodiscard]] static std::vector<std::unique_ptr<BaseRoom>> CloneRooms(
        const std::vector<std::unique_ptr<BaseRoom>>& rooms);

    // Ищет номер по числу; возвращает nullptr, если такого номера нет (обычный результат поиска)
    [[nodiscard]] BaseRoom* FindRoomOrNull(int roomNumber) const;

    // Есть ли в отеле номер с таким числом
    [[nodiscard]] bool RoomExists(int roomNumber) const;

    // Возвращает номер по числу. Бросает RoomNotFound, если такого номера нет
    [[nodiscard]] BaseRoom& FindRoom(int roomNumber);

public:
    // Создаёт отель "Без названия" без номеров
    Hotel();

    // Создаёт отель с названием. Бросает InvalidHotelData, если название пустое
    explicit Hotel(const std::string& name);

    // Копирование глубокое: копируются номера (Clone) и все остальные данные отеля
    Hotel(const Hotel& other);
    Hotel& operator=(const Hotel& other);

    Hotel(Hotel&& other) noexcept = default;
    Hotel& operator=(Hotel&& other) noexcept = default;
    ~Hotel() noexcept = default;

    /*=============Номера================*/

    // Добавляет номер в отель; владение переходит к отелю (std::move).
    // Бросает std::invalid_argument (пустой указатель) и DuplicateRoom (номер уже есть)
    void AddRoom(std::unique_ptr<BaseRoom> room);

    // Печатает описание всех свободных номеров
    void PrintAvailableRooms() const;


    /*===== лр6 перегрузка методов =====*/

    // Версия 1: заселение в номер с заданным числом.
    // Бросает RoomNotFound, а также исключения BaseRoom::CheckIn (RoomOccupied, RoomNotReady):
    // исключение пролетает сквозь Hotel к вызывающему коду
    void CheckInGuestToRoom(std::shared_ptr<Guest> guest, int roomNumber);

    // Версия 2: номер не задан - гость заселяется в первый свободный.
    // Бросает NoAvailableRoom, если свободных номеров нет
    void CheckInGuestToRoom(std::shared_ptr<Guest> guest);

    // Выселяет гостя из номера по числу. Бросает RoomNotFound и RoomEmpty
    void CheckOutFromRoom(int roomNumber);

    // Уборка номера по числу: после выезда номер снова готов к заселению.
    // Бросает RoomNotFound, а также RoomOccupied, если в номере кто-то живёт
    void CleanRoom(int roomNumber);

    // Возвращает номер по числу только для чтения. Бросает RoomNotFound
    [[nodiscard]] const BaseRoom& GetRoom(int roomNumber) const;

    // Сколько номеров свободно (std::count_if)
    [[nodiscard]] int CountAvailable() const;

    // лр7: сортировка номеров по цене за ночь (std::ranges::sort с лямбдой-правилом).
    // Переставляются только указатели, номера остаются на месте
    void SortRoomsByPrice();

    // лр7: сортировка по числу-номеру через operator<=> из лр 6 (*left < *right)
    void SortRoomsByNumber();

    // лр7: самый дешёвый / самый дорогой номер (std::min_element / std::max_element).
    // Возвращается указатель на сам номер, а не на элемент вектора: он остаётся действительным
    // при сортировке и добавлении номеров. nullptr, если в отеле нет номеров
    [[nodiscard]] const BaseRoom* FindCheapestRoom() const;
    [[nodiscard]] const BaseRoom* FindDearestRoom() const;

    // лр7: первый свободный номер не дороже бюджета (std::find_if, бюджет захвачен по значению).
    // nullptr, если подходящего нет
    [[nodiscard]] const BaseRoom* FindAvailableUnderPrice(double budget) const;

    // лр7: подборка свободных номеров (std::copy_if). Указатели на номера отеля, не копии:
    // подборка должна жить не дольше отеля. Владения нет
    [[nodiscard]] std::vector<const BaseRoom*> CollectAvailableRooms() const;

    // лр7: цены всех номеров по порядку (std::transform)
    [[nodiscard]] std::vector<double> CollectPrices() const;

    // лр7: есть ли номера, ожидающие уборки (std::any_of)
    [[nodiscard]] bool HasRoomsNeedingCleaning() const;

    /*=============Очередь ожидания=============*/

    // Ставит гостя в конец очереди. Бросает std::invalid_argument, если имя пустое
    void AddToWaitlist(std::string_view guestName);

    // Убирает гостя из очереди (std::erase). true, если гость в очереди был
    bool RemoveFromWaitlist(std::string_view guestName);

    // Стоит ли гость в очереди (std::ranges::find)
    [[nodiscard]] bool IsInWaitlist(std::string_view guestName) const;

    // Печатает очередь по порядку
    void PrintWaitlist() const;

    // Сколько гостей в очереди
    [[nodiscard]] int WaitlistSize() const;

    // лр7: упорядочить очередь по алфавиту. У list свой метод sort: std::sort нужен доступ
    // по номеру, а элементы списка по номеру не достать
    void SortWaitlist();

    // лр7: снимок очереди в виде вектора (std::copy). Копия не зависит от очереди
    [[nodiscard]] std::vector<std::string> ArchiveWaitlist() const;

    /*=============Долги=============*/

    // Записывает долг гостя; повторный вызов суммирует. Бросает std::invalid_argument при пустом имени
    void AddDebt(std::string_view guestName, Rubles amount);

    // Гость гасит часть долга или весь долг. Запись с нулевой суммой остаётся в map до тех пор,
    // пока её не уберёт ClearPaidDebts. Бросает std::invalid_argument, если у гостя нет долга
    // или сумма платежа больше долга
    void PayDebt(std::string_view guestName, Rubles amount);

    // Долг гостя; 0, если гостя нет в списке должников (operator[] не используется,
    // чтобы чтение не создавало запись)
    [[nodiscard]] Rubles DebtOf(std::string_view guestName) const;

    // Сумма всех долгов (std::accumulate)
    [[nodiscard]] Rubles TotalDebt() const;

    // Печатает долги по алфавиту фамилий
    void PrintDebts() const;

    // лр7: удаляет погашенные долги, то есть записи с нулевой суммой (std::erase_if для map).
    // Возвращает, сколько записей удалено
    int ClearPaidDebts();

    // лр7: сколько гостей должны больше установленного порога. Лямбда с захватом [this]
    // читает поле m_debtLimit текущего объекта: меняется порог - меняется результат
    [[nodiscard]] int CountDebtorsOverLimit() const;
    void SetDebtLimit(Rubles limit);
    [[nodiscard]] Rubles GetDebtLimit() const;

    // лр7: фамилии должников с долгом больше limit, по алфавиту.
    // Конвейер представлений views::filter | views::transform, результат копируется в вектор
    [[nodiscard]] std::vector<std::string> CollectDebtorNames(Rubles limit) const;
   

    /*=============Прайс-лист, счета, оплата=============*/

     // Печатает прайс-лист услуг (std::array)
    void PrintPriceList() const;

    // Базовая цена услуги по прайс-листу (std::find_if по array).
    // Бросает UnknownService, если услуги нет в прайс-листе
    [[nodiscard]] static double BaseServicePrice(std::string_view serviceName);

    // лр6: цена услуги для тарифа, заданного интерфейсом: 0, если услуга включена в тариф
    [[nodiscard]] static double PriceUnderTariff(const IIncludedServices& tariff, std::string_view serviceName);

    // лр5: цена услуги для конкретного номера. dynamic_cast выясняет, умеет ли номер
    // включать услуги в тариф (Стандарт и Люкс - да, Эконом - нет)
    [[nodiscard]] double ServicePriceFor(const BaseRoom& room, std::string_view serviceName) const;

    // лр6, перегрузка по типу второго параметра. Версия 1: номер передан объектом.
    // Полная стоимость проживания с услугами гостя. Услуги суммируются std::accumulate
    // с лямбдой [this, &room]. Бросает MinStayViolation и UnknownService
    [[nodiscard]] double FormBill(const Guest& guest, const BaseRoom& room, int nights) const;

    // Версия 2: номер задан числом. Бросает RoomNotFound
    [[nodiscard]] double FormBill(const Guest& guest, int roomNumber, int nights) const;

    // Печатает счёт: проживание, каждую услугу с ценой для этого номера и итог
    void PrintBill(const Guest& guest, const BaseRoom& room, int nights) const;

    // лр7: печатает только платные услуги гостя: те, которые не входят в тариф номера.
    // Представление views::filter; лямбда захватывает [this, &room]
    void PrintPaidServices(const Guest& guest, const BaseRoom& room) const;

    // Выставляет счёт: считает по FormBill, переводит в Rubles и запоминает в m_bills
    Rubles IssueBill(const Guest& guest, const BaseRoom& room, int nights);

    // Сумма всех выставленных счетов
    [[nodiscard]] Rubles TotalBills() const;

    // лр7: сортировка счетов по сумме; правило сравнения - operator<=> у Rubles (лр 6)
    void SortBills();

    // лр7: счета как std::span - «окно» на вектор без копирования (см. HotelMath.hpp: Total).
    // Окно действительно, пока в отель не выставлен новый счёт: vector может переехать в новую память
    [[nodiscard]] std::span<const Rubles> GetBills() const;

    // лр7: запись оплаты в журнал. Payment - variant из трёх способов: наличные, карта, списание
    void AddPayment(Payment payment);

    // Печатает журнал оплат: std::visit с набором лямбд Overloaded, по лямбде на каждый вариант.
    // Забыть вариант нельзя - не скомпилируется
    void PrintPayments() const;

    // Сумма всех денег в журнале: обобщённая лямбда в std::visit с if constexpr (requires ...);
    // у списания суммы нет, оно не учитывается
    [[nodiscard]] Rubles TotalPaid() const;

    // Первая оплата картой. true — если такая оплата есть, данные копируются в result.
    // Возвращается копия, а не указатель на элемент вектора: указатель «повис» бы
    // после следующего AddPayment (vector переезжает в новую память).
    // Внутри — std::get_if и std::get (памятка, §4), std::optional не используется
    bool FindCardPayment(CardPayment& result) const;

    // Оплачивает счёт гостя: записывает оплату в журнал, а непокрытый остаток - в долг.
    // Наличные и карта покрывают свою сумму, списание закрывает счёт целиком.
    // Возвращает остаток, записанный в долг (0, если счёт закрыт полностью).
    // Бросает std::invalid_argument, если наличных внесено меньше, чем к оплате
    Rubles SettleBill(std::string_view guestName, Rubles bill, Payment payment);

    /*=============Геттеры================*/

    // Название отеля
    [[nodiscard]] std::string GetName() const;

    // Количество номеров в отеле
    [[nodiscard]] int GetRoomCount() const;
};

