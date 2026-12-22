using System;
using System.Collections.Generic;
using System.Linq;

namespace KursVar_2
{
    public class Hotel
    {
        // Одна строка прайс-листа
        private sealed record ServicePrice(string Name, double Price);

        private readonly string _name;

        // лр7: List<BaseRoom> вместо ручного массива с ResizeArray.
        // Коллекции .net хранят ссылки, поэтому объекты базового и производного классов
        // кладутся напрямую: List<BaseRoom> с EconomyRoom, StandartRoom, LuxuryRoom.
        // Умные указатели не нужны — память освобождает сборщик мусора, срезки нет
        private readonly List<BaseRoom> _rooms = new List<BaseRoom>();

        // лр7: очередь ожидания. LinkedList — аналог std::list: гость может уйти
        // из середины, удаление не сдвигает остальные элементы
        private readonly LinkedList<string> _waitlist = new LinkedList<string>();

        // лр7: SortedDictionary — аналог std::map:
        // поиск по ключу и обход по порядку ключей, то есть по алфавиту фамилий
        private readonly SortedDictionary<string, Rubles> _debts = new SortedDictionary<string, Rubles>();

        // лр7: выставленные счета и журнал оплат
        private readonly List<Rubles> _bills = new List<Rubles>();
        private readonly List<Payment> _payments = new List<Payment>();

        // Порог долга по умолчанию, рублей: выше него гость считается должником
        // (см. CountDebtorsOverLimit)
        private const long DEFAULT_DEBT_LIMIT_RUBLES = 1000;

        // Порог долга, выше которого гость считается должником
        private Rubles _debtLimit = new Rubles(DEFAULT_DEBT_LIMIT_RUBLES);

        // лр7: массив фиксированного размера — аналог std::array<ServicePrice, 4>.
        // Услуг ровно четыре, набор не меняется
        private static readonly ServicePrice[] SERVICE_PRICES =
        {
            new ServicePrice("Завтрак",   300.0),
            new ServicePrice("Парковка",  200.0),
            new ServicePrice("Прачечная", 500.0),
            new ServicePrice("Такси",     700.0)
        };

        public Hotel(string name)
        {
            if (string.IsNullOrEmpty(name))
            {
                throw new InvalidHotelDataException();
            }
            _name = name;
        }

        /*=============Номерной фонд================*/

        public void AddRoom(BaseRoom room)
        {
            if (room == null)
            {
                throw new ArgumentNullException(nameof(room), "нельзя добавить в отель пустой номер");
            }
            // Any — аналог std::ranges::any_of
            if (_rooms.Any(r => r.Number == room.Number))
            {
                throw new DuplicateRoomException(room.Number);
            }
            _rooms.Add(room);
            Console.WriteLine(" Номер {0} добавлен в отель \"{1}\".", room.Number, _name);
        }

        public BaseRoom GetRoom(int roomNumber)
        {
            // Find — аналог std::ranges::find_if: вернёт null, если не найден
            BaseRoom? room = _rooms.Find(r => r.Number == roomNumber);
            if (room == null)
            {
                throw new RoomNotFoundException(roomNumber);
            }
            return room;
        }

        public void PrintAvailableRooms()
        {
            Console.WriteLine("=== Свободные номера в отеле \"{0}\" ===", _name);
            if (!_rooms.Any(r => r.IsAvailable()))
            {
                Console.WriteLine("Свободных номеров нет.");   // обычный результат, не ошибка
            }
            // Where ленивое — аналог std::views::filter: отбор идёт при обходе в foreach
            foreach (BaseRoom room in _rooms.Where(r => r.IsAvailable()))
            {
                Console.WriteLine("  " + room.GetDescription());
            }
            Console.WriteLine("=========================================");
        }

        // Принимает текущий номер через this (демонстрация передачи this, лр 4)
        public void RegisterRoom(BaseRoom room)
        {
            Console.WriteLine($" Отель {_name} зарегистрировал номер {room.Number}");
        }

        /*===== лр6: перегрузка методов =====*/
        public void CheckInGuestToRoom(Guest guest, int roomNumber) => GetRoom(roomNumber).CheckIn(guest);

        public void CheckInGuestToRoom(Guest guest)
        {
            BaseRoom? room = _rooms.Find(r => r.IsAvailable());
            if (room == null)
            {
                throw new NoAvailableRoomException(_name);
            }
            room.CheckIn(guest);
        }

        public void CheckOutFromRoom(int roomNumber) => GetRoom(roomNumber).CheckOut();

        // Уборка номера по числу: после выезда номер снова готов к заселению.
        // Бросает RoomNotFoundException, а также RoomOccupiedException,
        // если в номере кто-то живёт
        public void CleanRoom(int roomNumber) => GetRoom(roomNumber).Clean();

        // Count с предикатом — аналог std::ranges::count_if
        public int CountAvailable() => _rooms.Count(r => r.IsAvailable());

        // лр7: Sort с лямбдой-правилом — аналог std::ranges::sort.
        // Правило отвечает «левый строго меньше правого»: возвращает < 0, 0, > 0
        public void SortRoomsByPrice()
            => _rooms.Sort((left, right) => left.PricePerNight.CompareTo(right.PricePerNight));

        // Sort без правила использует IComparable<BaseRoom> (лр 5) — аналог operator<=> из лр 6
        public void SortRoomsByNumber() => _rooms.Sort();

        // MinBy / MaxBy — аналоги std::min_element / std::max_element с проекцией.
        // null, если в отеле нет номеров
        public BaseRoom? FindCheapestRoom() => _rooms.MinBy(r => r.PricePerNight);
        public BaseRoom? FindDearestRoom() => _rooms.MaxBy(r => r.PricePerNight);

        // budget захвачен лямбдой; в C# захватывается сама переменная (как [&] в C++)
        public BaseRoom? FindAvailableUnderPrice(double budget)
            => _rooms.Find(r => r.IsAvailable() && r.PricePerNight <= budget);

        // Where(...).ToList() — аналог std::copy_if.
        // В C++ копируются сырые указатели (unique_ptr не копируется),
        // в C# коллекция и так хранит ссылки — подборка не владеет номерами
        public List<BaseRoom> CollectAvailableRooms() => _rooms.Where(r => r.IsAvailable()).ToList();

        // Select — аналог std::transform / std::views::transform
        public List<double> CollectPrices() => _rooms.Select(r => r.PricePerNight).ToList();

        // Any — аналог std::ranges::any_of
        public bool HasRoomsNeedingCleaning() => _rooms.Any(r => r.Status == "Требуется уборка");

        /*=============Очередь ожидания (LinkedList)================*/

        public void AddToWaitlist(string guestName)
        {
            if (string.IsNullOrEmpty(guestName))
            {
                throw new ArgumentException("имя гостя в очереди не может быть пустым");
            }
            _waitlist.AddLast(guestName);
            Console.WriteLine(" Гость {0} поставлен в очередь отеля \"{1}\".", guestName, _name);
        }

        // Remove — аналог std::erase (remove + erase одной функцией)
        public bool RemoveFromWaitlist(string guestName)
        {
            bool removed = _waitlist.Remove(guestName);
            if (removed)
            {
                Console.WriteLine(" Гость {0} удалён из очереди.", guestName);
            }
            return removed;
        }

        // Contains — аналог std::ranges::find (по равенству)
        public bool IsInWaitlist(string guestName) => _waitlist.Contains(guestName);

        public void PrintWaitlist()
        {
            Console.WriteLine("=== Очередь ожидания в отеле \"{0}\" ===", _name);
            if (_waitlist.Count == 0)
            {
                Console.WriteLine("Очередь пуста.");
            }
            foreach (string guestName in _waitlist)
            {
                Console.WriteLine("  " + guestName);
            }
            Console.WriteLine("=========================================");
        }

        public int WaitlistSize => _waitlist.Count;

        // У LinkedList нет Sort — как и у std::list нет std::sort.
        // В C++ у списка свой метод sort(), в C# упорядочиваем через OrderBy и перекладываем
        public void SortWaitlist()
        {
            List<string> sorted = _waitlist.OrderBy(name => name).ToList();
            _waitlist.Clear();
            foreach (string name in sorted)
            {
                _waitlist.AddLast(name);
            }
        }

        // ToList() — аналог std::ranges::copy: независимый снимок очереди
        public List<string> ArchiveWaitlist() => _waitlist.ToList();

        /*=============Долги гостей (SortedDictionary)================*/

        public void AddDebt(string guestName, Rubles amount)
        {
            if (string.IsNullOrEmpty(guestName))
            {
                throw new ArgumentException("имя должника не может быть пустым");
            }
            // Аналог m_debts[name] += amount: у std::map operator[] сам создаёт нулевую запись.
            // У SortedDictionary индексатор только читает/пишет, поэтому TryGetValue:
            // если ключа нет, current = default(Rubles) = 0 руб.
            _debts.TryGetValue(guestName, out Rubles current);
            _debts[guestName] = current + amount;
        }

        public void PayDebt(string guestName, Rubles amount)
        {
            if (!_debts.TryGetValue(guestName, out Rubles debt))
            {
                throw new ArgumentException("у гостя " + guestName + " нет долга");
            }
            if (amount > debt)
            {
                throw new ArgumentException("сумма платежа больше долга гостя " + guestName);
            }
            _debts[guestName] = debt - amount;
        }

        public Rubles DebtOf(string guestName)
            => _debts.TryGetValue(guestName, out Rubles debt) ? debt : new Rubles();

        public Rubles TotalDebt()
        {
            // Суммирования в списке алгоритмов памятки нет — обычный обход, как в Total
            Rubles sum = new Rubles();
            foreach (KeyValuePair<string, Rubles> entry in _debts)
            {
                sum += entry.Value;
            }
            return sum;
        }

        public void PrintDebts()
        {
            Console.WriteLine("=== Долги гостей отеля \"{0}\" ===", _name);
            if (_debts.Count == 0)
            {
                Console.WriteLine("Долгов нет.");
            }
            foreach (KeyValuePair<string, Rubles> entry in _debts)   // обход по алфавиту
            {
                Console.WriteLine("  {0}: {1}", entry.Key, entry.Value);
            }
            Console.WriteLine("=========================================");
        }

        // Аналог std::erase_if для map. Менять словарь во время обхода нельзя,
        // поэтому ключи сначала собираются в список (Where + Select + ToList)
        public int ClearPaidDebts()
        {
            List<string> paid = _debts
                .Where(entry => entry.Value == new Rubles())
                .Select(entry => entry.Key)
                .ToList();
            foreach (string name in paid)
            {
                _debts.Remove(name);
            }
            return paid.Count;
        }

        // Лямбда читает поле _debtLimit: в C# this захватывается неявно,
        // писать [this] не нужно. Аналог [this] из C++.
        // Меняется порог — меняется результат, лямбду пересоздавать не надо
        public int CountDebtorsOverLimit() => _debts.Count(entry => entry.Value > _debtLimit);

        public void SetDebtLimit(Rubles limit) => _debtLimit = limit;
        public Rubles GetDebtLimit() => _debtLimit;

        // Where | Select — аналог конвейера views::filter | views::transform
        public List<string> CollectDebtorNames(Rubles limit) => _debts
            .Where(entry => entry.Value > limit)
            .Select(entry => entry.Key)
            .ToList();

        /*=============Прайс-лист, счета, оплата=============*/

        public void PrintPriceList()
        {
            Console.WriteLine("=== Прайс-лист услуг отеля \"{0}\" ===", _name);
            foreach (ServicePrice entry in SERVICE_PRICES)
            {
                Console.WriteLine("  {0}: {1}", entry.Name, entry.Price);
            }
            Console.WriteLine("=========================================");
        }

        public static double BaseServicePrice(string serviceName)
        {
            // FirstOrDefault — аналог find_if по массиву: null, если услуги нет
            ServicePrice? entry = SERVICE_PRICES.FirstOrDefault(e => e.Name == serviceName);
            if (entry == null)
            {
                throw new UnknownServiceException(serviceName);
            }
            return entry.Price;
        }

        // Работа через интерфейс: класс номера неизвестен (лр 5)
        public static double PriceUnderTariff(IIncludedServices tariff, string serviceName)
            => tariff.IncludesService(serviceName) ? 0.0 : BaseServicePrice(serviceName);

        public double ServicePriceFor(BaseRoom room, string serviceName)
            => room is IIncludedServices tariff
                ? PriceUnderTariff(tariff, serviceName)
                : BaseServicePrice(serviceName);

        /*===== лр6: перегрузка по типу второго параметра =====*/
        public double FormBill(Guest guest, BaseRoom room, int nights)
        {
            double sum = room.CalculateCost(nights);   // виртуальный метод, позднее связывание
            foreach (string service in guest.GetServices())
            {
                sum += ServicePriceFor(room, service);
            }
            return sum;
        }

        public double FormBill(Guest guest, int roomNumber, int nights)
            => FormBill(guest, GetRoom(roomNumber), nights);

        public void PrintBill(Guest guest, BaseRoom room, int nights)
        {
            double total = FormBill(guest, room, nights);   // итог считается до печати
            Console.WriteLine("--- Счёт: номер {0}, {1} ноч. ---", room.Number, nights);
            Console.WriteLine("  Проживание: {0}", room.CalculateCost(nights));
            foreach (string service in guest.GetServices())
            {
                Console.WriteLine("  {0}: {1}", service, ServicePriceFor(room, service));
            }
            Console.WriteLine("  Итого: {0}", total);
        }

        // Where ленивое; лямбда захватывает this (для ServicePriceFor) и room
        public void PrintPaidServices(Guest guest, BaseRoom room)
        {
            IEnumerable<string> paid = guest.GetServices()
                .Where(service => ServicePriceFor(room, service) > 0.0);
            Console.WriteLine("=== Услуги гостя {0}, не входящие в тариф номера {1} ===",
                guest.Name, room.Number);
            foreach (string service in paid)
            {
                Console.WriteLine("  {0}: {1}", service, ServicePriceFor(room, service));
            }
            Console.WriteLine("=========================================");
        }

        public Rubles IssueBill(Guest guest, BaseRoom room, int nights)
        {
            Rubles bill = Rubles.FromAmount(FormBill(guest, room, nights));
            _bills.Add(bill);
            return bill;
        }

        // List, в отличие от vector, не отдаёт непрерывную память напрямую,
        // поэтому ToArray() делает копию. std::span в C++ смотрел на вектор без копирования
        public Rubles TotalBills() => HotelMath.Total(_bills.ToArray());

        // Sort без правила — работает IComparable<Rubles> (аналог operator<=> у Rubles)
        public void SortBills() => _bills.Sort();

        public IReadOnlyList<Rubles> Bills => _bills;

        /*=============Оплаты: abstract record + switch вместо variant=============*/

        public void AddPayment(Payment payment)
        {
            if (payment == null)
            {
                throw new ArgumentNullException(nameof(payment));
            }
            _payments.Add(payment);
        }

        public void PrintPayments()
        {
            Console.WriteLine("=== Оплаты счетов в отеле \"{0}\" ===", _name);
            if (_payments.Count == 0)
            {
                Console.WriteLine("Оплат нет.");
            }
            foreach (Payment payment in _payments)
            {
                // switch по образцу — аналог std::visit с Overloaded.
                // Ветка _ обязательна: C#, в отличие от std::visit, не проверяет полноту
                string text = payment switch
                {
                    CashPayment cash => $"  наличными {cash.Amount}, внесено {cash.Given}, сдача {cash.Given - cash.Amount}",
                    CardPayment card => $"  картой *{card.LastDigits} {card.Amount}",
                    WriteOff writeOff => $"  списан: {writeOff.Reason}",
                    _ => throw new ArgumentOutOfRangeException(nameof(payment))
                };
                Console.WriteLine(text);
            }
            Console.WriteLine("=========================================");
        }

        // Аналог обобщённой лямбды в std::visit: наличные и карта дают сумму,
        // списание — нет. В C++ ветка отсекалась через if constexpr (requires ...),
        // в C# это обычный switch с веткой по умолчанию
        public Rubles TotalPaid()
        {
            Rubles paid = new Rubles();
            foreach (Payment payment in _payments)
            {
                paid += payment switch
                {
                    CashPayment cash => cash.Amount,
                    CardPayment card => card.Amount,
                    _ => new Rubles()   // списание — не деньги, в сумму не входит
                };
            }
            return paid;
        }

        // Find + as (лр 5) — аналог find_if с std::get_if.
        // null, если оплат картой не было; возвращается ссылка на объект, а не на элемент списка
        public CardPayment? FindCardPayment() => _payments.Find(p => p is CardPayment) as CardPayment;

        // Оплачивает счёт: оплата в журнал, непокрытый остаток — в долг
        public Rubles SettleBill(string guestName, Rubles bill, Payment payment)
        {
            Rubles covered = payment switch
            {
                CashPayment cash => cash.Given < cash.Amount
                    ? throw new ArgumentException("наличных внесено меньше, чем к оплате")
                    : cash.Amount,
                CardPayment card => card.Amount,
                WriteOff => bill,   // списание закрывает счёт целиком
                _ => throw new ArgumentOutOfRangeException(nameof(payment))
            };
            // Всё, что могло бросить исключение, уже выполнено — дальше меняем состояние
            Rubles debt = bill - (covered < bill ? covered : bill);
            if (debt > new Rubles())
            {
                AddDebt(guestName, debt);
            }
            AddPayment(payment);
            return debt;
        }

        public string Name => _name;
        public int RoomCount => _rooms.Count;
    }
}