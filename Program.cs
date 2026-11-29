using System;
using System.Globalization;

namespace KursVar_2
{
    // Явный вызов "деструктора"
    public sealed class IssueLog : IDisposable
    {
        private readonly string _roomNumber;

        public IssueLog(string roomNumber)
        {
            _roomNumber = roomNumber;
            Console.WriteLine($"[+] Журнал уборки открыт для номера {_roomNumber}");
        }

        public void Write(string line) => Console.WriteLine($"  {line}");
        public void Dispose() => Console.WriteLine($"[-] Журнал уборки закрыт для номера {_roomNumber}");//освобождается ресурс
    }

    class Program
    {

        static void Main()
        {

            // Эконом интерфейс IIncludedServices НЕ реализует
            EconomyRoom economy = new EconomyRoom(101, 2000);
            StandartRoom standard = new StandartRoom(201, 5000);
            LuxuryRoom luxury = new LuxuryRoom(301, 10000);

            // Работаем через ссылки на интерфейс: конкретный класс здесь не важен
            Console.WriteLine("\n=== 1. Интерфейс IIncludedServices ===");
            IIncludedServices standardTariff = standard;
            IIncludedServices luxuryTariff = luxury;
            Console.WriteLine($"Стандарт включает завтрак: {standardTariff.IncludesService("Завтрак")}");
            Console.WriteLine($"Стандарт включает парковку: {standardTariff.IncludesService("Парковка")}");
            Console.WriteLine($"Люкс включает парковку: {luxuryTariff.IncludesService("Парковка")}");


            // PriceUnderTariff принимает IIncludedServices и не знает, Стандарт это или Люкс
            Console.WriteLine("\n=== 2. Функция, работающая через интерфейс ===");
            Console.WriteLine($"Стандарт, завтрак: {Hotel.PriceUnderTariff(standard, "Завтрак")}");
            Console.WriteLine($"Люкс, парковка: {Hotel.PriceUnderTariff(luxury, "Парковка")}");
            Console.WriteLine($"Стандарт, такси: {Hotel.PriceUnderTariff(standard, "Такси")}");


            // class StandartRoom : BaseRoom, IIncludedServices
            // В C# один базовый КЛАСС + сколько угодно интерфейсов
            Console.WriteLine("\n=== 3. Множественное наследование ===");
            BaseRoom asRoom = standard;
            IIncludedServices asContract = standard;
            Console.WriteLine($"Как номер (BaseRoom): {asRoom.GetDescription()}");
            Console.WriteLine($"Как тариф (IIncludedServices): завтрак включён = {asContract.IncludesService("Завтрак")}");


            Console.WriteLine("\n=== 4. Раннее и позднее связывание ===");

            BaseRoom room = economy;   // тот же объект, но переменная базового типа
            // GetKind() без virtual, в EconomyRoom помечен new -> СКРЫТИЕ (раннее связывание)
            Console.WriteLine($"economy.GetKind(): {economy.GetKind()}");
            Console.WriteLine($"room.GetKind(): {room.GetKind()}");

            // GetDescription() — virtual + override -> версия наследника (позднее связывание)
            Console.WriteLine($"room.GetDescription(): {room.GetDescription()}");


            Console.WriteLine("\n=== 6. Конфигурирование объекта поведения ===");
            // Статическое конфигурирование, правило задано в конструкторе
            Booking booking = new Booking("Иван Иванов", 201, 5000, new StandardCancellation());
            Console.WriteLine($"Стандарт, отмена за 30 ч: {booking.CancellationPenalty(30)}");

            // Динамическое конфигурирование
            booking.Policy = new EconomyCancellation();
            Console.WriteLine($"Эконом, отмена за 30 ч: {booking.CancellationPenalty(30)}");
            Console.WriteLine($"Эконом, отмена за 10 ч: {booking.CancellationPenalty(10)}");

            booking.Policy = new FreeCancellation();
            Console.WriteLine($"Промо, отмена за 10 ч: {booking.CancellationPenalty(10)}");


            Console.WriteLine("\n=== 7. Исключения ===");

            Hotel hotel = new Hotel("Ромашка");   // отель владеет своими номерами
            hotel.AddRoom(new EconomyRoom(101, 2000));
            hotel.AddRoom(new StandartRoom(201, 5000));
            hotel.AddRoom(new LuxuryRoom(301, 10000));

            Guest guest = new Guest("Иван Иванов", "1234 567890");
            Guest second = new Guest("Пётр Петров", "9876 543210");

            // Успешные действия
            hotel.CheckInGuestToRoom(guest, 201);
            guest.WithService("Завтрак").WithService("Парковка").WithService("Прачечная");

            // Нарушение: номер занят. using + finally — ресурс освобождается при любом исходе
            using (var log = new IssueLog("201"))
            {
                try
                {
                    hotel.CheckInGuestToRoom(second, 201);
                }
                catch (RoomOccupiedException e)              // частный тип — первым
                {
                    Console.WriteLine($"перехвачено: {e.Message} — гость поставлен в очередь");
                }
                catch (HotelException e)                     // общий предок ошибок времени работы
                {
                    Console.WriteLine($"ошибка отеля: {e.Message}");
                }
                finally
                {
                    log.Write("попытка заселения обработана");   // выполняется всегда
                }
            }
            Console.WriteLine(hotel.GetRoom(201));   // строгая гарантия: состояние не изменилось

            // Нарушение: услуга уже заказана
            try
            {
                guest.RequestService("Завтрак");
            }
            catch (DuplicateServiceException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            // Нарушение: минимальный срок Люкса
            try
            {
                Console.WriteLine(hotel.FormBill(guest, hotel.GetRoom(301), 1));
            }
            catch (MinStayViolationException e)
            {
                Console.WriteLine($"перехвачено: {e.Message} — минимум {e.MinNights} ночи, предлагаем Стандарт");
            }

            // Нарушение: дубликат номера в отеле
            try
            {
                hotel.AddRoom(new EconomyRoom(201, 4000));
            }
            catch (DuplicateRoomException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            // Нарушение: услуги нет в прайс-листе отеля
            try
            {
                Console.WriteLine(hotel.ServicePriceFor(hotel.GetRoom(101), "Караоке"));
            }
            catch (UnknownServiceException e)
            {
                Console.WriteLine($"перехвачено: {e.Message} — услуги нет в прайсе");
            }

            // Общий обработчик действительно срабатывает: ArgumentNullException
            try
            {
                hotel.AddRoom(null);
            }
            catch (DuplicateRoomException e)
            {
                Console.WriteLine($"перехвачено (частный): {e.Message}");
            }
            catch (Exception e)   // здесь программа продолжает работу и сообщает об ошибке
            {
                Console.WriteLine($"перехвачено (общий): {e.Message}");
            }

            // Нарушение данных: объект с неверными данными не создаётся вовсе
            try
            {
                EconomyRoom bad = new EconomyRoom(-5, 2000);
                Console.WriteLine(bad.Number);
            }
            catch (InvalidRoomDataException e)
            {
                Console.WriteLine($"перехвачено: {e.Message} — номер не создан");
            }

            // Нарушение: отмена после заезда. Booking станет мусором, память освободит GC
            try
            {
                Booking temp = new Booking("Пётр Петров", 301, 10000, new StandardCancellation());
                Console.WriteLine(temp.CancellationPenalty(-1));
            }
            catch (InvalidBookingDataException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            // Выезд и счёт
            hotel.CheckOutFromRoom(201);
            hotel.PrintBill(guest, hotel.GetRoom(201), 4);

            // Нарушение: повторный выезд
            try
            {
                hotel.CheckOutFromRoom(201);
            }
            catch (RoomEmptyException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            // Нарушение: номера нет в отеле
            try
            {
                hotel.CheckOutFromRoom(999);
            }
            catch (RoomNotFoundException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            Console.WriteLine($"\nСоздано номеров за программу: {BaseRoom.GetRoomCounter()}");
            Console.WriteLine("=== Конец ===");
        }
    }
}