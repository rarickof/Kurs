using System;
using System.Collections.Generic;
using System.Diagnostics.CodeAnalysis;
using System.Globalization;
using System.Text;

namespace KursVar_2
{
    // Консольное приложение «Мини-гостиница»: вся работа с пользователем.
    // Вся работа в консоли происходит здесь: меню из десяти разделов, безопасный ввод
    // данных и вызовы методов предметных классов. Сама предметная логика здесь не
    // дублируется - консольный слой только запрашивает данные и печатает результаты.
    internal class Program
    {
        /*=============Демонстрационные данные: название и номера отеля при запуске=============*/

        // Название отеля, с которым приложение запускается
        private const string DEMO_HOTEL_NAME = "Ромашка";

        // Эконом-номер на первом этаже
        private const int DEMO_ECONOMY_NUMBER = 101;
        private const double DEMO_ECONOMY_PRICE = 2500.0;

        // Второй эконом-номер, дешевле первого
        private const int DEMO_ECONOMY_SECOND_NUMBER = 102;
        private const double DEMO_ECONOMY_SECOND_PRICE = 2000.0;

        // Стандарт-номер: завтрак входит в стоимость проживания
        private const int DEMO_STANDARD_NUMBER = 201;
        private const double DEMO_STANDARD_PRICE = 5000.0;

        // Люкс: завтрак и парковка в тарифе, плюс наценка за премиум-обслуживание
        private const int DEMO_LUXURY_NUMBER = 301;
        private const double DEMO_LUXURY_PRICE = 10000.0;

        /*=============Константы правил скидок (лр7: правило хранится в Func<Rubles, Rubles>)=============*/

        // Скидка постоянного гостя, процентов от суммы счёта
        private const int LOYALTY_DISCOUNT_PERCENT = 10;

        // Скидка по промо-акции, процентов от суммы счёта
        private const int PROMO_DISCOUNT_PERCENT = 20;

        // Скидка сотруднику: сумма счёта делится на это число (половина)
        private const int STAFF_DISCOUNT_SHARE = 2;

        // Потолок промо-скидки, рублей: скидка больше этой суммы не даётся
        private const long PROMO_DISCOUNT_CAP_RUBLES = 5000;

        // Столько процентов составляет целая сумма: процент / TOTAL_PERCENTS - доля скидки
        private const int TOTAL_PERCENTS = 100;

        /*=============Пункты главного меню=============*/

        private const int MENU_ROOMS = 1;       // номера
        private const int MENU_GUESTS = 2;      // гости и услуги
        private const int MENU_STAY = 3;        // заселение и выселение
        private const int MENU_WAITLIST = 4;    // очередь ожидания
        private const int MENU_DEBTS = 5;       // долги гостей
        private const int MENU_BILLING = 6;     // счета и оплата
        private const int MENU_BOOKING = 7;     // бронирование
        private const int MENU_DISCOUNT = 8;    // скидки
        private const int MENU_STATS = 9;       // статистика
        private const int MENU_CATALOG = 10;    // каталог номеров (обобщённый класс)
        private const int MENU_EXIT = 0;        // выход из приложения

        /*=============Ввод с консоли=============*/

        // Сообщение при вводе не числа
        private const string NOT_A_NUMBER = "  Ошибка: ожидается число, повторите ввод.";

        // Сообщение при закрытом вводе (конец потока, Ctrl+Z + Enter)
        private const string INPUT_CLOSED = "\nВвод из консоли закрыт. Работа приложения завершена.";

        // Что делать при закрытом вводе: данных больше не будет, продолжать нельзя.
        // Печатает сообщение и завершает приложение с нулевым кодом.
        // DoesNotReturn сообщает компилятору: после вызова управление не вернётся,
        // поэтому ReadLine после проверки может вернуть строку без пометки «возможно null»
        [DoesNotReturn]
        private static void OnInputClosed()
        {
            Console.WriteLine(INPUT_CLOSED);
            Environment.Exit(0);
        }

        // Печатает приглашение и читает строку целиком.
        // При интерактивном вводе читаем посимвольно через Console.ReadKey:
        // символ приходит напрямую из события клавиатуры в Unicode и не зависит
        // от кодовых страниц консоли - кириллица никогда не искажается.
        // Если ввод перенаправлен (из файла) или ReadKey недоступен,
        // используем обычный Console.ReadLine
        private static string ReadLine(string prompt)
        {
            Console.Write(prompt);

            try
            {
                if (!Console.IsInputRedirected)
                {
                    var line = new System.Text.StringBuilder();
                    while (true)
                    {
                        var key = Console.ReadKey(intercept: true);
                        if (key.Key == ConsoleKey.Enter)
                        {
                            Console.WriteLine();
                            return line.ToString();
                        }
                        if (key.Key == ConsoleKey.Backspace)
                        {
                            if (line.Length > 0)
                            {
                                line.Remove(line.Length - 1, 1);
                                Console.Write("\b \b");   // стереть символ с экрана
                            }
                            continue;
                        }
                        if ((key.Modifiers & ConsoleModifiers.Control) != 0)
                        {
                            continue;   // служебные сочетания (Ctrl+...) игнорируем
                        }
                        if (key.KeyChar != '\0')
                        {
                            line.Append(key.KeyChar);
                            Console.Write(key.KeyChar);   // печатаем введённый символ
                        }
                    }
                }
            }
            catch (Exception)
            {
                // ReadKey недоступен - прочитаем строку через ReadLine ниже
            }

            string? line2 = Console.ReadLine();
            if (line2 is null)
            {
                OnInputClosed();
            }
            // При вводе с консоли в конце строки может остаться невидимый '\r':
            // без TrimEnd имя гостя затиралось следующим текстом строки
            return line2.TrimEnd('\r');
        }

        // Печатает приглашение и читает целое число; неверный ввод повторяется.
        // TryParse вместо исключений: неверная строка - не ситуация «нарушено правило»,
        // а обычный результат проверки
        private static int ReadInt(string prompt)
        {
            while (true)
            {
                Console.Write(prompt);
                string? line = Console.ReadLine();
                if (line is null)
                {
                    OnInputClosed();
                }
                if (int.TryParse(line, out int value))
                {
                    return value;
                }
                Console.WriteLine(NOT_A_NUMBER);
            }
        }

        // Печатает приглашение и читает целое число не меньше нуля
        private static int ReadNonNegativeInt(string prompt)
        {
            while (true)
            {
                int value = ReadInt(prompt);
                if (value >= 0)
                {
                    return value;
                }
                Console.WriteLine("  Ошибка: число должно быть не меньше нуля.");
            }
        }

        // Печатает приглашение и читает вещественное число; неверный ввод повторяется.
        // Сначала пробуется текущая культура (запятая), затем инвариантная (точка),
        // поэтому работает и «2500,50», и «2500.50»
        private static double ReadDouble(string prompt)
        {
            while (true)
            {
                Console.Write(prompt);
                string? line = Console.ReadLine();
                if (line is null)
                {
                    OnInputClosed();
                }
                if (double.TryParse(line, NumberStyles.Float, CultureInfo.CurrentCulture, out double value)
                    || double.TryParse(line, NumberStyles.Float, CultureInfo.InvariantCulture, out value))
                {
                    return value;
                }
                Console.WriteLine(NOT_A_NUMBER);
            }
        }

        // Печатает приглашение и читает вещественное число строго больше нуля
        private static double ReadPositiveDouble(string prompt)
        {
            while (true)
            {
                double value = ReadDouble(prompt);
                if (value > 0.0)
                {
                    return value;
                }
                Console.WriteLine("  Ошибка: число должно быть больше нуля.");
            }
        }

        // Читает денежную сумму: рубли и копейки отдельными целыми числами.
        // InvalidMoneyDataException от конструктора Rubles обрабатывается повтором ввода
        private static Rubles ReadRubles(string prompt)
        {
            while (true)
            {
                long rubles = ReadInt(prompt + ", руб.: ");
                int kopecks = ReadInt(prompt + ", копейки (0..99): ");
                try
                {
                    return new Rubles(rubles, kopecks);
                }
                catch (InvalidMoneyDataException error)
                {
                    Console.WriteLine("  " + error.Message + ", повторите ввод.");
                }
            }
        }

        /*=============Вспомогательные операции=============*/

        // Печатает заголовок раздела
        private static void PrintTitle(string title)
        {
            Console.WriteLine("\n=== " + title + " ===");
        }

        // Гость по имени; null, если гостя с таким именем нет
        private static Guest? FindGuestOrNull(SortedDictionary<string, Guest> guests, string guestName)
        {
            // TryGetValue, а не индексатор: поиск не должен регистрировать нового гостя
            return guests.TryGetValue(guestName, out Guest? guest) ? guest : null;
        }

        // Запрашивает имя и возвращает гостя; null, если такого нет
        private static Guest? PickGuest(SortedDictionary<string, Guest> guests)
        {
            string name = ReadLine("Имя гостя: ");
            Guest? guest = FindGuestOrNull(guests, name);
            if (guest == null)
            {
                Console.WriteLine("Гостя \"" + name + "\" нет в списке (зарегистрируйте его в разделе «гости и услуги»).");
            }
            return guest;
        }

        // Способ оплаты, собранный из ответов пользователя
        private static Payment ReadPayment(Rubles bill)
        {
            PrintTitle("Способ оплаты");
            Console.WriteLine("  1 - наличные (сумма счёта: " + bill + ")");
            Console.WriteLine("  2 - банковская карта");
            Console.WriteLine("  3 - списание (компенсация, счёт закрывается целиком)");

            switch (ReadInt("Выбор: "))
            {
                case 1:
                {
                    Rubles given = ReadRubles("Внесено");
                    return new CashPayment(bill, given);
                }
                case 2:
                {
                    string digits = ReadLine("Последние 4 цифры карты: ");
                    return new CardPayment(bill, digits);
                }
                case 3:
                {
                    string reason = ReadLine("Причина списания: ");
                    return new WriteOff(reason);
                }
                default:
                    throw new ArgumentException("нет такого способа оплаты");
            }
        }

        // Правило отмены брони, выбранное пользователем
        private static ICancellationPolicy ReadCancellationPolicy()
        {
            PrintTitle("Правило отмены брони");
            Console.WriteLine("  1 - стандарт: бесплатно не позднее чем за 48 часов");
            Console.WriteLine("  2 - эконом: бесплатно не позднее чем за 24 часа, иначе половина ночи");
            Console.WriteLine("  3 - промо: отмена бесплатна в любой момент");

            switch (ReadInt("Выбор: "))
            {
                case 1: return new StandardCancellation();
                case 2: return new EconomyCancellation();
                case 3: return new FreeCancellation();
                default:
                    throw new ArgumentException("нет такого правила отмены");
            }
        }

        // Бронирование по номеру в списке; null, если номер неверный
        private static Booking? FindBookingOrNull(List<Booking> bookings, int index)
        {
            if (index < 0 || index >= bookings.Count)
            {
                Console.WriteLine("Брони с номером " + index + " нет.");
                return null;
            }
            return bookings[index];
        }

        // Печатает список бронирований с порядковыми номерами
        private static void PrintBookings(List<Booking> bookings)
        {
            if (bookings.Count == 0)
            {
                Console.WriteLine("Бронирований нет.");
                return;
            }
            PrintTitle("Бронирования");
            for (int index = 0; index < bookings.Count; index++)
            {
                Booking booking = bookings[index];
                Console.WriteLine("  " + index + ": гость " + booking.GuestName
                    + ", номер " + booking.RoomNumber
                    + ", цена ночи " + booking.NightPrice + " руб.");
            }
        }

        /*=============Интерактивные операции=============*/

        // Читает категорию, число и цену, добавляет новый номер в отель
        private static void AddRoomInteractive(Hotel hotel)
        {
            PrintTitle("Добавление номера");
            Console.WriteLine("Категория: 1 - эконом, 2 - стандарт (завтрак в тарифе),"
                + " 3 - люкс (завтрак и парковка в тарифе, минимум 2 ночи)");
            int category = ReadInt("Выбор: ");
            int number = ReadInt("Число-номер комнаты (> 0): ");
            double price = ReadPositiveDouble("Цена за ночь (руб.): ");

            switch (category)
            {
                case 1:
                    hotel.AddRoom(new EconomyRoom(number, price));
                    break;
                case 2:
                    hotel.AddRoom(new StandartRoom(number, price));
                    break;
                case 3:
                    hotel.AddRoom(new LuxuryRoom(number, price));
                    break;
                default:
                    Console.WriteLine("Нет такой категории, номер не добавлен.");
                    break;
            }
        }

        // Читает имя и паспорт, регистрирует нового гостя
        private static void AddGuestInteractive(SortedDictionary<string, Guest> guests)
        {
            PrintTitle("Регистрация гостя");
            string name = ReadLine("Имя гостя: ");
            if (guests.ContainsKey(name))
            {
                Console.WriteLine("Гость с таким именем уже зарегистрирован.");
                return;
            }
            string passport = ReadLine("Паспорт (серия и номер): ");

            // Конструктор гостя при пустом имени или паспорте бросит InvalidGuestDataException
            guests[name] = new Guest(name, passport);
            Console.WriteLine(" Гость " + name + " зарегистрирован.");
        }

        // Заказывает выбранному гостю услугу из прайс-листа
        private static void RequestServiceInteractive(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            Guest? guest = PickGuest(guests);
            if (guest == null)
            {
                return;
            }
            hotel.PrintPriceList();
            string service = ReadLine("Название услуги: ");

            try
            {
                // Проверка по прайс-листу: неизвестной услуги не будет ни в счёте, ни в списке гостя
                double price = Hotel.BaseServicePrice(service);
                guest.RequestService(service);
                Console.WriteLine("  Цена по прайс-листу: " + price + " руб.");
            }
            catch (UnknownServiceException)
            {
                Console.WriteLine("Услуги \"" + service + "\" нет в прайс-листе отеля.");
            }
        }

        // Заселяет гостя в номер (версия выбирается в подменю)
        private static void CheckInInteractive(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            Guest? guest = PickGuest(guests);
            if (guest == null)
            {
                return;
            }
            Console.WriteLine("  1 - в конкретный номер, 2 - в первый свободный");
            int mode = ReadInt("Выбор: ");

            if (mode == 1)
            {
                int roomNumber = ReadInt("Номер комнаты: ");
                hotel.CheckInGuestToRoom(guest, roomNumber);   // версия 1 перегрузки
            }
            else if (mode == 2)
            {
                hotel.CheckInGuestToRoom(guest);               // версия 2 перегрузки
            }
            else
            {
                Console.WriteLine("Нет такого варианта, заселение не выполнено.");
            }
        }

        // Выставляет счёт гостю и проводит оплату
        private static void IssueAndSettleBill(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            Guest? guest = PickGuest(guests);
            if (guest == null)
            {
                return;
            }
            int roomNumber = ReadInt("Номер комнаты: ");
            int nights = ReadNonNegativeInt("Число ночей: ");

            // Выставление счёта: сумма запоминается в отеле и возвращается
            Rubles bill = hotel.IssueBill(guest, hotel.GetRoom(roomNumber), nights);
            Console.WriteLine(" Счёт выставлен: " + bill);

            Console.WriteLine("  1 - оплатить сейчас, 0 - оставить неоплаченным");
            if (ReadInt("Выбор: ") != 1)
            {
                return;
            }

            Payment payment = ReadPayment(bill);
            Rubles debt = hotel.SettleBill(guest.Name, bill, payment);
            if (debt > new Rubles())
            {
                Console.WriteLine(" Непокрытый остаток " + debt
                    + " записан в долг гостю " + guest.Name);
            }
            else
            {
                Console.WriteLine(" Счёт закрыт полностью, долга нет.");
            }
        }

        // Читает данные нового бронирования и запоминает его
        private static void AddBookingInteractive(List<Booking> bookings)
        {
            PrintTitle("Новое бронирование");
            string guestName = ReadLine("Имя гостя: ");
            int roomNumber = ReadInt("Число-номер комнаты (> 0): ");
            double nightPrice = ReadPositiveDouble("Цена одной ночи (руб.): ");
            ICancellationPolicy policy = ReadCancellationPolicy();

            // Бронирование хранит переданное правило отмены (объект поведения)
            bookings.Add(new Booking(guestName, roomNumber, nightPrice, policy));
        }

        // Правило скидки для калькулятора, выбранное пользователем.
        // В C# лямбда захватывает саму переменную (в отличие от копии в C++),
        // поэтому изменение percent после SetRule тоже увидит правило в поле
        private static void ChooseDiscountRule(DiscountCalculator discount)
        {
            PrintTitle("Правило скидки");
            Console.WriteLine("  1 - без скидки");
            Console.WriteLine("  2 - процент от счёта (ввести)");
            Console.WriteLine("  3 - постоянный гость: " + LOYALTY_DISCOUNT_PERCENT + " %");
            Console.WriteLine("  4 - промо: " + PROMO_DISCOUNT_PERCENT + " %, но не больше "
                + PROMO_DISCOUNT_CAP_RUBLES + " руб.");
            Console.WriteLine("  5 - сотрудник: половина суммы счёта");

            switch (ReadInt("Выбор: "))
            {
                case 1:
                    discount.SetRule(_ => new Rubles());
                    break;

                case 2:
                {
                    int percent = ReadNonNegativeInt("Процент скидки: ");
                    discount.SetRule(amount => amount * percent / TOTAL_PERCENTS);
                    break;
                }

                case 3:
                    discount.SetRule(amount => amount * LOYALTY_DISCOUNT_PERCENT / TOTAL_PERCENTS);
                    break;

                case 4:
                {
                    Rubles promoCap = new Rubles(PROMO_DISCOUNT_CAP_RUBLES);   // потолок скидки
                    discount.SetRule(amount =>
                    {
                        Rubles share = amount * PROMO_DISCOUNT_PERCENT / TOTAL_PERCENTS;
                        return share < promoCap ? share : promoCap;
                    });
                    break;
                }

                case 5:
                    discount.SetRule(amount => amount / STAFF_DISCOUNT_SHARE);
                    break;

                default:
                    Console.WriteLine("Нет такого правила, прежнее сохранено.");
                    return;
            }
            Console.WriteLine(" Правило скидки обновлено.");
        }

        /*=============Разделы главного меню=============*/

        // Номера: добавление, списки, сортировки, поиск
        private static void RoomsMenu(Hotel hotel)
        {
            while (true)
            {
                PrintTitle("Номера");
                Console.WriteLine("  1 - добавить номер");
                Console.WriteLine("  2 - список свободных номеров");
                Console.WriteLine("  3 - сортировка номеров по цене за ночь");
                Console.WriteLine("  4 - сортировка номеров по числу-номеру");
                Console.WriteLine("  5 - самый дешёвый и самый дорогой номер");
                Console.WriteLine("  6 - подобрать свободный номер под бюджет");
                Console.WriteLine("  7 - уборка номера");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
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
                            Console.Write("Цены после сортировки по возрастанию: ");
                            HotelMath.PrintAll(hotel.CollectPrices());
                            break;

                        case 4:
                            hotel.SortRoomsByNumber();
                            Console.WriteLine("Номера упорядочены по возрастанию чисел-номеров.");
                            hotel.PrintAvailableRooms();
                            break;

                        case 5:
                        {
                            BaseRoom? cheapest = hotel.FindCheapestRoom();
                            BaseRoom? dearest = hotel.FindDearestRoom();
                            if (cheapest == null || dearest == null)
                            {
                                Console.WriteLine("В отеле ещё нет номеров.");
                                break;
                            }
                            Console.WriteLine("Самый дешёвый: номер " + cheapest.Number
                                + ", цена " + cheapest.PricePerNight + " руб./ночь");
                            Console.WriteLine("Самый дорогой: номер " + dearest.Number
                                + ", цена " + dearest.PricePerNight + " руб./ночь");
                            break;
                        }

                        case 6:
                        {
                            double budget = ReadDouble("Бюджет за ночь (руб.): ");
                            BaseRoom? found = hotel.FindAvailableUnderPrice(budget);
                            if (found == null)
                            {
                                Console.WriteLine("Свободного номера не дороже " + budget + " руб. нет.");
                            }
                            else
                            {
                                Console.WriteLine("Подошёл номер " + found.Number
                                    + ", цена " + found.PricePerNight + " руб./ночь");
                            }
                            break;
                        }

                        case 7:
                        {
                            int roomNumber = ReadInt("Номер комнаты: ");
                            hotel.CleanRoom(roomNumber);
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Гости: регистрация, услуги, информация
        private static void GuestsMenu(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            while (true)
            {
                PrintTitle("Гости и услуги");
                Console.WriteLine("  1 - зарегистрировать гостя");
                Console.WriteLine("  2 - список гостей");
                Console.WriteLine("  3 - заказать услугу");
                Console.WriteLine("  4 - отменить услугу по названию");
                Console.WriteLine("  5 - отменить услугу по позиции");
                Console.WriteLine("  6 - информация о госте");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                            AddGuestInteractive(guests);
                            break;

                        case 2:
                            if (guests.Count == 0)
                            {
                                Console.WriteLine("Гостей пока нет.");
                                break;
                            }
                            PrintTitle("Гости отеля \"" + hotel.Name + "\"");
                            foreach (KeyValuePair<string, Guest> entry in guests)   // обход по алфавиту имён
                            {
                                Console.WriteLine("  " + entry.Key
                                    + " (паспорт " + entry.Value.Passport
                                    + ", услуг: " + entry.Value.ServicesCount + ")");
                            }
                            break;

                        case 3:
                            RequestServiceInteractive(hotel, guests);
                            break;

                        case 4:
                        {
                            Guest? guest = PickGuest(guests);
                            if (guest == null)
                            {
                                break;
                            }
                            string service = ReadLine("Название услуги: ");
                            guest.CancelService(service);   // версия 1 перегрузки: по названию
                            break;
                        }

                        case 5:
                        {
                            Guest? guest = PickGuest(guests);
                            if (guest == null)
                            {
                                break;
                            }
                            int position = ReadNonNegativeInt("Позиция услуги в списке (с нуля): ");
                            guest.CancelService(position);   // версия 2 перегрузки: по позиции
                            break;
                        }

                        case 6:
                        {
                            Guest? guest = PickGuest(guests);
                            if (guest == null)
                            {
                                break;
                            }
                            Console.WriteLine(guest);   // ToString
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Заселение и выселение, уборка номеров
        private static void StayMenu(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            while (true)
            {
                PrintTitle("Заселение и выселение");
                Console.WriteLine("  1 - заселить гостя");
                Console.WriteLine("  2 - выселить гостя из номера");
                Console.WriteLine("  3 - уборка номера");
                Console.WriteLine("  4 - есть ли номера, ожидающие уборки");
                Console.WriteLine("  5 - информация о номере");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                            CheckInInteractive(hotel, guests);
                            break;

                        case 2:
                        {
                            int roomNumber = ReadInt("Номер комнаты: ");
                            hotel.CheckOutFromRoom(roomNumber);
                            break;
                        }

                        case 3:
                        {
                            int roomNumber = ReadInt("Номер комнаты: ");
                            hotel.CleanRoom(roomNumber);
                            break;
                        }

                        case 4:
                            Console.WriteLine("Номера, ожидающие уборки: "
                                + (hotel.HasRoomsNeedingCleaning() ? "есть" : "нет"));
                            break;

                        case 5:
                        {
                            int roomNumber = ReadInt("Номер комнаты: ");
                            Console.WriteLine(hotel.GetRoom(roomNumber));   // ToString номера
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Очередь ожидания
        private static void WaitlistMenu(Hotel hotel)
        {
            while (true)
            {
                PrintTitle("Очередь ожидания");
                Console.WriteLine("  1 - поставить гостя в очередь");
                Console.WriteLine("  2 - убрать гостя из очереди");
                Console.WriteLine("  3 - стоит ли гость в очереди");
                Console.WriteLine("  4 - печать очереди");
                Console.WriteLine("  5 - упорядочить очередь по алфавиту");
                Console.WriteLine("  6 - сколько гостей в очереди");
                Console.WriteLine("  7 - снять копию очереди");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                            hotel.AddToWaitlist(ReadLine("Имя гостя: "));
                            break;

                        case 2:
                        {
                            string name = ReadLine("Имя гостя: ");
                            if (!hotel.RemoveFromWaitlist(name))
                            {
                                Console.WriteLine("Гостя \"" + name + "\" в очереди нет.");
                            }
                            break;
                        }

                        case 3:
                        {
                            string name = ReadLine("Имя гостя: ");
                            Console.WriteLine("Гость \"" + name + "\" "
                                + (hotel.IsInWaitlist(name) ? "стоит" : "не стоит")
                                + " в очереди.");
                            break;
                        }

                        case 4:
                            hotel.PrintWaitlist();
                            break;

                        case 5:
                            hotel.SortWaitlist();
                            Console.WriteLine("Очередь упорядочена по алфавиту.");
                            hotel.PrintWaitlist();
                            break;

                        case 6:
                            Console.WriteLine("В очереди гостей: " + hotel.WaitlistSize);
                            break;

                        case 7:
                        {
                            List<string> archive = hotel.ArchiveWaitlist();
                            Console.Write("Снимок очереди: ");
                            HotelMath.PrintAll(archive);
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Долги гостей
        private static void DebtsMenu(Hotel hotel)
        {
            while (true)
            {
                PrintTitle("Долги гостей");
                Console.WriteLine("  1 - начислить долг");
                Console.WriteLine("  2 - погасить долг (частично или полностью)");
                Console.WriteLine("  3 - долг конкретного гостя");
                Console.WriteLine("  4 - печать всех долгов и общей суммы");
                Console.WriteLine("  5 - убрать погашенные записи");
                Console.WriteLine("  6 - порог должника и должники сверх порога");
                Console.WriteLine("  7 - должники с долгом больше заданной суммы");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                        {
                            string name = ReadLine("Имя гостя: ");
                            Rubles amount = ReadRubles("Сумма долга");
                            hotel.AddDebt(name, amount);
                            Console.WriteLine(" Долг гостя " + name + ": " + hotel.DebtOf(name));
                            break;
                        }

                        case 2:
                        {
                            string name = ReadLine("Имя гостя: ");
                            Rubles amount = ReadRubles("Сумма платежа");
                            hotel.PayDebt(name, amount);
                            Console.WriteLine(" Остаток долга " + name + ": " + hotel.DebtOf(name));
                            break;
                        }

                        case 3:
                        {
                            string name = ReadLine("Имя гостя: ");
                            Console.WriteLine(" Долг гостя " + name + ": " + hotel.DebtOf(name));
                            break;
                        }

                        case 4:
                            hotel.PrintDebts();
                            Console.WriteLine("Всего долгов: " + hotel.TotalDebt());
                            break;

                        case 5:
                            Console.WriteLine("Убрано погашенных записей: " + hotel.ClearPaidDebts());
                            break;

                        case 6:
                            Console.WriteLine("Текущий порог должника: " + hotel.GetDebtLimit());
                            hotel.SetDebtLimit(ReadRubles("Новый порог"));
                            Console.WriteLine("Должников свыше порога: " + hotel.CountDebtorsOverLimit());
                            break;

                        case 7:
                        {
                            Rubles limit = ReadRubles("Минимальная сумма долга");
                            List<string> names = hotel.CollectDebtorNames(limit);
                            if (names.Count == 0)
                            {
                                Console.WriteLine("Таких должников нет.");
                                break;
                            }
                            Console.Write("Должники с долгом больше " + limit + ": ");
                            HotelMath.PrintAll(names);
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Прайс-лист, счета, оплата
        private static void BillingMenu(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            while (true)
            {
                PrintTitle("Счета и оплата");
                Console.WriteLine("  1 - прайс-лист услуг");
                Console.WriteLine("  2 - напечатать счёт (без выставления)");
                Console.WriteLine("  3 - выставить счёт и принять оплату");
                Console.WriteLine("  4 - выставленные счета и их сумма");
                Console.WriteLine("  5 - журнал оплат и поиск оплаты картой");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                            hotel.PrintPriceList();
                            break;

                        case 2:
                        {
                            Guest? guest = PickGuest(guests);
                            if (guest == null)
                            {
                                break;
                            }
                            int roomNumber = ReadInt("Номер комнаты: ");
                            int nights = ReadNonNegativeInt("Число ночей: ");
                            hotel.PrintBill(guest, hotel.GetRoom(roomNumber), nights);
                            break;
                        }

                        case 3:
                            IssueAndSettleBill(hotel, guests);
                            break;

                        case 4:
                            hotel.SortBills();
                            Console.Write("Счета по возрастанию: ");
                            HotelMath.PrintAll(hotel.Bills);
                            Console.WriteLine("Всего выставлено счетов на сумму: " + hotel.TotalBills());
                            break;

                        case 5:
                        {
                            hotel.PrintPayments();
                            Console.WriteLine("Принято денег (списание не считается): " + hotel.TotalPaid());

                            CardPayment? card = hotel.FindCardPayment();
                            Console.WriteLine(card != null
                                ? "Первая оплата картой: *" + card.LastDigits
                                : "Оплат картой не было.");
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Бронирования и правила отмены
        private static void BookingMenu(List<Booking> bookings)
        {
            while (true)
            {
                PrintTitle("Бронирование");
                Console.WriteLine("  1 - создать бронирование");
                Console.WriteLine("  2 - список бронирований");
                Console.WriteLine("  3 - штраф за отмену бронирования");
                Console.WriteLine("  4 - сменить правило отмены");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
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
                            Booking? booking = FindBookingOrNull(bookings, ReadNonNegativeInt("Номер брони в списке: "));
                            if (booking == null)
                            {
                                break;
                            }
                            int hours = ReadNonNegativeInt("За сколько часов до заезда отменяем: ");
                            Console.WriteLine(" Штраф за отмену: " + booking.CancellationPenalty(hours) + " руб.");
                            break;
                        }

                        case 4:
                        {
                            Booking? booking = FindBookingOrNull(bookings, ReadNonNegativeInt("Номер брони в списке: "));
                            if (booking == null)
                            {
                                break;
                            }
                            // Свойство Policy проверяет правило до замены: прежнее остаётся при ошибке
                            booking.Policy = ReadCancellationPolicy();
                            Console.WriteLine(" Правило отмены заменено.");
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Калькулятор скидок
        private static void DiscountMenu(DiscountCalculator discount)
        {
            while (true)
            {
                PrintTitle("Скидки");
                Console.WriteLine("  1 - выбрать правило скидки");
                Console.WriteLine("  2 - посчитать скидку для суммы счёта");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                            ChooseDiscountRule(discount);
                            break;

                        case 2:
                        {
                            Rubles bill = ReadRubles("Сумма счёта");
                            Console.WriteLine(" Скидка: " + discount.DiscountFor(bill)
                                + ", к оплате: " + discount.TotalFor(bill));
                            break;
                        }

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        // Сводная статистика по отелю
        private static void StatsMenu(Hotel hotel, SortedDictionary<string, Guest> guests)
        {
            PrintTitle("Статистика отеля \"" + hotel.Name + "\"");

            int total = hotel.RoomCount;
            int available = hotel.CountAvailable();
            Console.WriteLine("  Номеров всего: " + total + ", свободно: " + available);

            // Обобщённый метод Percent: доля свободных номеров в процентах.
            // Деление на ноль (номеров нет) - обычная ситуация, перехватывается
            try
            {
                Console.WriteLine("  Доля свободных номеров: " + HotelMath.Percent(available, total) + " %");
            }
            catch (ArgumentException)
            {
                Console.WriteLine("  Доля свободных номеров: номеров нет, процент не считается");
            }

            Console.WriteLine("  Гостей зарегистрировано: " + guests.Count);
            Console.WriteLine("  Гостей в очереди ожидания: " + hotel.WaitlistSize);
            Console.WriteLine("  Сумма долгов гостей: " + hotel.TotalDebt());
            Console.WriteLine("  Сумма выставленных счетов: " + hotel.TotalBills());
            Console.WriteLine("  Принято денег оплатами: " + hotel.TotalPaid());
            Console.WriteLine("  Номеров создано за работу программы: " + BaseRoom.GetRoomCounter());
        }

        // Каталог номеров (лр6: обобщённый класс RoomCatalog<T>).
        // Два каталога: общий BaseRoom и отдельный EconomyRoom - так видно, что
        // RoomCatalog<EconomyRoom> и RoomCatalog<BaseRoom> - разные типы
        private static void CatalogMenu(Hotel hotel, RoomCatalog<BaseRoom> catalogAll, RoomCatalog<EconomyRoom> catalogEconomy)
        {
            while (true)
            {
                PrintTitle("Каталог номеров (обобщённый класс)");
                Console.WriteLine("  Общий каталог \"" + catalogAll.Name + "\": номеров " + catalogAll.Count
                    + ", свободно " + catalogAll.CountAvailable());
                Console.WriteLine("  Каталог эконома \"" + catalogEconomy.Name + "\": номеров " + catalogEconomy.Count
                    + ", свободно " + catalogEconomy.CountAvailable());
                Console.WriteLine("  1 - добавить номер из отеля в каталог");
                Console.WriteLine("  2 - показать номер по позиции (индексатор)");
                Console.WriteLine("  3 - изъять номер из каталога");
                Console.WriteLine("  4 - забрать все номера из каталога эконома в общий (TakeAll)");
                Console.WriteLine("  0 - назад");

                int choice = ReadInt("Выбор: ");
                try
                {
                    switch (choice)
                    {
                        case 1:
                        {
                            BaseRoom room = hotel.GetRoom(ReadInt("Номер комнаты из отеля: "));
                            // Проверка типа: эконом попадает в свой каталог (точный тип T),
                            // остальные - в общий. RoomCatalog<EconomyRoom> принял бы только эконом
                            if (room is EconomyRoom economy)
                            {
                                catalogEconomy.Add(economy);
                                Console.WriteLine(" Номер добавлен в каталог эконом-номеров.");
                            }
                            else
                            {
                                catalogAll.Add(room);
                                Console.WriteLine(" Номер добавлен в общий каталог.");
                            }
                            break;
                        }

                        case 2:
                        {
                            Console.WriteLine("  1 - общий каталог, 2 - каталог эконома");
                            int which = ReadInt("Выбор: ");
                            int index = ReadNonNegativeInt("Позиция (с нуля): ");
                            // Индексатор возвращает точный тип T без приведения типа
                            BaseRoom room = which == 2
                                ? (BaseRoom)catalogEconomy[index]
                                : catalogAll[index];
                            Console.WriteLine("  " + room);
                            break;
                        }

                        case 3:
                        {
                            Console.WriteLine("  1 - общий каталог, 2 - каталог эконома");
                            int which = ReadInt("Выбор: ");
                            int index = ReadNonNegativeInt("Позиция (с нуля): ");
                            BaseRoom released = which == 2
                                ? (BaseRoom)catalogEconomy.ReleaseAt(index)
                                : catalogAll.ReleaseAt(index);
                            Console.WriteLine(" Изъят номер: " + released);
                            break;
                        }

                        case 4:
                            // TakeAll<U> с ограничением where U : T: общий каталог может забрать
                            // каталог эконома (эконом - тоже BaseRoom), наоборот - нельзя
                            catalogAll.TakeAll(catalogEconomy);
                            Console.WriteLine(" Все номера каталога эконома перенесены в общий каталог.");
                            break;

                        case 0:
                            return;

                        default:
                            Console.WriteLine("Нет такого пункта меню.");
                            break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
        }

        /*=============Главный цикл и наполнение=============*/

        // Наполняет отель демонстрационными номерами при запуске
        private static void SeedDemoRooms(Hotel hotel)
        {
            hotel.AddRoom(new EconomyRoom(DEMO_ECONOMY_NUMBER, DEMO_ECONOMY_PRICE));
            hotel.AddRoom(new EconomyRoom(DEMO_ECONOMY_SECOND_NUMBER, DEMO_ECONOMY_SECOND_PRICE));
            hotel.AddRoom(new StandartRoom(DEMO_STANDARD_NUMBER, DEMO_STANDARD_PRICE));
            hotel.AddRoom(new LuxuryRoom(DEMO_LUXURY_NUMBER, DEMO_LUXURY_PRICE));
        }

        // Основной цикл: печать меню и вызов выбранного раздела до команды «выход»
        private static void Run(Hotel hotel, SortedDictionary<string, Guest> guests, List<Booking> bookings,
            DiscountCalculator discount, RoomCatalog<BaseRoom> catalogAll, RoomCatalog<EconomyRoom> catalogEconomy)
        {
            PrintTitle("Приложение \"Мини-гостиница\", отель \"" + hotel.Name + "\"");

            while (true)
            {
                Console.WriteLine("\n=== ГЛАВНОЕ МЕНЮ ===");
                Console.WriteLine("  " + MENU_ROOMS + " - номера");
                Console.WriteLine("  " + MENU_GUESTS + " - гости и услуги");
                Console.WriteLine("  " + MENU_STAY + " - заселение и выселение");
                Console.WriteLine("  " + MENU_WAITLIST + " - очередь ожидания");
                Console.WriteLine("  " + MENU_DEBTS + " - долги гостей");
                Console.WriteLine("  " + MENU_BILLING + " - счета и оплата");
                Console.WriteLine("  " + MENU_BOOKING + " - бронирование");
                Console.WriteLine("  " + MENU_DISCOUNT + " - скидки");
                Console.WriteLine("  " + MENU_STATS + " - статистика");
                Console.WriteLine("  " + MENU_CATALOG + " - каталог номеров (обобщённый класс)");
                Console.WriteLine("  " + MENU_EXIT + " - выход");

                int choice = ReadInt("Выбор: ");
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
                        case MENU_CATALOG: CatalogMenu(hotel, catalogAll, catalogEconomy); break;
                        default: Console.WriteLine("Нет такого пункта меню."); break;
                    }
                }
                catch (Exception error)
                {
                    Console.WriteLine("Ошибка: " + error.Message);
                }
            }
            Console.WriteLine("Работа приложения завершена. Всего доброго!");
        }

        /*=============Точка входа=============*/

        // Приложение «Мини-гостиница»: точка входа.
        // Создаёт отель и остальные данные приложения, наполняет отель демонстрационными
        // номерами и передаёт управление главному меню до выбора пункта «выход»
        static void Main()
        {
            // Кириллица в консоли: переводим ввод и вывод консоли в utf-8, чтобы русские
            // имена вводились и печатались корректно. При перенаправленных потоках смена
            // кодировки может быть недоступна - тогда работаем со значениями по умолчанию
            try
            {
                Console.OutputEncoding = System.Text.Encoding.UTF8;
                Console.InputEncoding = System.Text.Encoding.UTF8;
            }
            catch (Exception)
            {
                // кодировку сменить не удалось - не критично
            }

            try
            {
                Hotel hotel = new Hotel(DEMO_HOTEL_NAME);                          // отель
                SortedDictionary<string, Guest> guests = new SortedDictionary<string, Guest>();   // гости по имени, обход по алфавиту
                List<Booking> bookings = new List<Booking>();                      // брони с правилами отмены
                DiscountCalculator discount = new DiscountCalculator(_ => new Rubles());   // по умолчанию скидки нет
                RoomCatalog<BaseRoom> catalogAll = new RoomCatalog<BaseRoom>("Общий каталог");      // обобщённый каталог номеров
                RoomCatalog<EconomyRoom> catalogEconomy = new RoomCatalog<EconomyRoom>("Каталог эконома");

                SeedDemoRooms(hotel);
                Run(hotel, guests, bookings, discount, catalogAll, catalogEconomy);
            }
            catch (Exception error)
            {
                // Сюда попадают только ошибки создания данных (например, InvalidHotelDataException):
                // все исключения внутри меню перехватываются в Run
                Console.WriteLine("Не удалось запустить приложение: " + error.Message);
                Environment.Exit(1);
            }
        }
    }
}
