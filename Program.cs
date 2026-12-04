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
            Console.OutputEncoding = System.Text.Encoding.UTF8;

            // Версию выбирает КОМПИЛЯТОР по числу и типам аргументов (статический полиморфизм).
            Console.WriteLine("\n=== 1. Перегрузка методов ===");

            Hotel hotel = new Hotel("Ромашка");
            hotel.AddRoom(new EconomyRoom(101, 2000));
            hotel.AddRoom(new StandartRoom(201, 5000));
            hotel.AddRoom(new LuxuryRoom(301, 10000));

            Guest guest = new Guest("Иван Иванов", "1234 567890");
            Guest second = new Guest("Пётр Петров", "9876 543210");

            // CheckInGuestToRoom: разное ЧИСЛО параметров
            hotel.CheckInGuestToRoom(guest, 201);   // 2 аргумента -> конкретный номер
            hotel.CheckInGuestToRoom(second);       // 1 аргумент  -> первый свободный (101)

            guest.WithService("Завтрак").WithService("Парковка").WithService("Прачечная");
            hotel.CheckOutFromRoom(201);

            // FormBill: разный ТИП второго параметра (BaseRoom / int)
            Console.WriteLine($"FormBill(guest, room, 4): {hotel.FormBill(guest, hotel.GetRoom(201), 4)}");
            Console.WriteLine($"FormBill(guest, 201, 4):  {hotel.FormBill(guest, 201, 4)}");

            // CancelService: строка -> по названию, число -> по позиции
            guest.CancelService("Парковка");
            guest.CancelService(0);
            Console.WriteLine(guest);   // ToString(): осталась только Прачечная

            // Перегрузка без номера: свободных не осталось -> исключение
            Guest third = new Guest("Сидоров А.", "1111 111111");
            hotel.CheckInGuestToRoom(third);        // займёт 301
            try
            {
                Guest fourth = new Guest("Алексеев Б.", "2222 222222");
                hotel.CheckInGuestToRoom(fourth);
            }
            catch (NoAvailableRoomException e)
            {
                Console.WriteLine($"перехвачено: {e.Message} — гость поставлен в очередь");
            }

            // Не скомпилируется:
            // public int  GetRoomCounter()  и  public double GetRoomCounter()
            // (отличие только по типу возврата — не перегрузка)

            Console.WriteLine("\n=== 2. Перегрузка операторов ===");

            // Арифметика денег. Составных операторов отдельно нет:
            // "bill += x" компилятор разворачивает в "bill = bill + x"
            Rubles nightPrice = new Rubles(5000);
            Rubles laundry = new Rubles(500);
            Rubles bill = nightPrice * 4 + laundry;
            Console.WriteLine($"5000 * 4 + 500 = {bill}");

            bill += new Rubles(0, 99);
            Console.WriteLine($"после += 0,99: {bill}");

            Rubles penalty = new Rubles(2500);
            penalty *= 2;
            Console.WriteLine($"штраф *= 2: {penalty}");
            Console.WriteLine($"4 * 5000 = {4 * nightPrice}");   // число слева — вторая версия оператора

            // Сравнение сумм: == и !=, < и >, <= и >= написаны парами
            Rubles fine = new Rubles(10);
            Rubles deposit = new Rubles(250, 50);
            Console.WriteLine($"fine < deposit: {fine < deposit}");
            Console.WriteLine($"fine == 10 руб: {fine == new Rubles(10)}");
            Console.WriteLine($"fine != deposit: {fine != deposit}");
            Console.WriteLine($"deposit >= fine: {deposit >= fine}");

            // Сравнение номеров: == и != поверх Equals и GetHashCode (ЛР 4)
            EconomyRoom roomA = new EconomyRoom(111, 2000);
            EconomyRoom roomB = new EconomyRoom(111, 3500);   // цена другая, номер тот же
            LuxuryRoom roomC = new LuxuryRoom(311, 10000);
            Console.WriteLine($"ReferenceEquals(roomA, roomB): {ReferenceEquals(roomA, roomB)}"); // False — разные объекты
            Console.WriteLine($"roomA == roomB: {roomA == roomB}");   // True — сравнение по содержимому
            Console.WriteLine($"roomA != roomC: {roomA != roomC}");
            Console.WriteLine($"roomA <  roomC: {roomA < roomC}");
            Console.WriteLine($"Equals: {roomA.Equals(roomB)}, хеши совпадают: {roomA.GetHashCode() == roomB.GetHashCode()}");
            BaseRoom asBase = roomA;
            Console.WriteLine($"asBase == roomB: {asBase == roomB}");  // через базовый тип категория не важна

            /*========== 3. Вместо friend: internal + ToString ==========*/
            Console.WriteLine("\n=== 3. Вместо friend: internal и ToString ===");

            // Вывод суммы: ToString() вместо operator<<, friend не нужен
            Rubles billMoney = Rubles.FromAmount(hotel.FormBill(guest, 201, 4));
            Console.WriteLine($"Счёт в деньгах: {billMoney}");

            // Аналог friend: функция ВНЕ структуры читает её internal-свойство Kopecks.
            // Разница: friend открывает закрытый член одной функции, internal — всем классам сборки.
            Console.WriteLine(HotelMath.FormatReceipt(billMoney));

            // Вывод иерархии: в C++ operator<< делегировал виртуальному GetDescription,
            // в C# описание настоящего типа даёт тот же виртуальный GetDescription()
            BaseRoom[] rooms =
            {
                new EconomyRoom(112, 2100),
                new StandartRoom(212, 5100),
                new LuxuryRoom(312, 11000)
            };
            foreach (BaseRoom r in rooms)
            {
                Console.WriteLine(r.GetDescription());   // позднее связывание
            }
            BaseRoom reference = rooms[2];
            Console.WriteLine($"Через ссылку на базу: {reference.GetDescription()}");


            Console.WriteLine("\n=== 4. Обобщённый метод Percent ===");

            Hotel branch = new Hotel("Филиал");
            branch.AddRoom(new EconomyRoom(121, 2000));
            branch.AddRoom(new EconomyRoom(122, 2000));
            branch.AddRoom(new StandartRoom(221, 5000));
            branch.AddRoom(new LuxuryRoom(321, 10000));
            Guest branchGuest = new Guest("Кузнецов В.", "4444 444444");
            branch.CheckInGuestToRoom(branchGuest, 121);

            // T = int: доля занятых номеров
            int occupied = branch.RoomCount - branch.CountAvailable();
            Console.WriteLine($"Занято {occupied} из {branch.RoomCount}: {HotelMath.Percent(occupied, branch.RoomCount):F2}%");

            // T = double: доля оплаченного счёта
            double total = hotel.FormBill(guest, 201, 4);
            double paid = 5000.0;
            Console.WriteLine($"Оплачено {paid} из {total}: {HotelMath.Percent(paid, total):F2}%");


            // C# при выводе типа выбирает double, потому что int неявно приводится к double.
            Console.WriteLine($"Percent(3, 12.0) = {HotelMath.Percent(3, 12.0):F2}%");

            try
            {
                Console.WriteLine(HotelMath.Percent(1, 0));
            }
            catch (ArgumentException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }


            Console.WriteLine("\n=== 5. Обобщённый класс RoomCatalog<T> ===");

            // Три варианта типа: EconomyRoom, StandartRoom, BaseRoom
            RoomCatalog<EconomyRoom> economyCatalog = new RoomCatalog<EconomyRoom>("Эконом");
            economyCatalog.Add(new EconomyRoom(131, 2000));
            economyCatalog.Add(new EconomyRoom(132, 2200));

            RoomCatalog<StandartRoom> standardCatalog = new RoomCatalog<StandartRoom>("Стандарт");
            standardCatalog.Add(new StandartRoom(231, 5000));

            RoomCatalog<BaseRoom> fundCatalog = new RoomCatalog<BaseRoom>("Весь фонд");
            fundCatalog.Add(new LuxuryRoom(331, 10000));
            fundCatalog.Add(new LuxuryRoom(332, 12000));

            // Индексатор возвращает точный тип T: методы наследника доступны без приведения
            Console.WriteLine($"economyCatalog[0].GetKind(): {economyCatalog[0].GetKind()}");
            Console.WriteLine($"fundCatalog[0].GetKind(): {fundCatalog[0].GetKind()}");
            Console.WriteLine($"economyCatalog[0]: {economyCatalog[0].GetDescription()}");

            // Обычные (необобщённые) методы
            Console.WriteLine($"Каталог \"{economyCatalog.Name}\": свободно {economyCatalog.CountAvailable()} из {economyCatalog.Count}");

            // обобщенный метод TakeAll<U>: свой параметр U помимо параметра класса T
            fundCatalog.TakeAll(economyCatalog);    // U = EconomyRoom
            fundCatalog.TakeAll(standardCatalog);   // U = StandartRoom
            Console.WriteLine($"После TakeAll: фонд={fundCatalog.Count}, эконом={economyCatalog.Count}, стандарт={standardCatalog.Count}");

            Guest catalogGuest = new Guest("Смирнов Д.", "5555 555555");
            fundCatalog[0].CheckIn(catalogGuest);
            Console.WriteLine($"Свободно в фонде: {fundCatalog.CountAvailable()} из {fundCatalog.Count}");
            for (int i = 0; i < fundCatalog.Count; i++)
            {
                Console.WriteLine($"  {fundCatalog[i].GetDescription()}");
            }

            // ReleaseAt — обычный метод: номер возвращается вызывающему коду
            BaseRoom taken = fundCatalog.ReleaseAt(fundCatalog.Count - 1);
            Console.WriteLine($"Изъят номер {taken.Number}, осталось {fundCatalog.Count}");
            Console.WriteLine($"Доля свободных в фонде: {HotelMath.Percent(fundCatalog.CountAvailable(), fundCatalog.Count):F2}%");

            try
            {
                Console.WriteLine(fundCatalog[100].Number);
            }
            catch (ArgumentOutOfRangeException e)
            {
                Console.WriteLine($"перехвачено: {e.Message}");
            }

            // Не скомпилируется:
            // var bad = new RoomCatalog<Guest>("Гости");   // CS0311: Guest не BaseRoom
            // economyCatalog.TakeAll(fundCatalog);         // CS0311: BaseRoom не EconomyRoom
            // economyCatalog.Add(new StandartRoom(232, 5000)); // CS1503: StandartRoom -> EconomyRoom

            // Операторы <, >, <=, >= выражены через CompareTo, поэтому равенство и порядок
            // идут по одному полю и не противоречат друг другу
            Console.WriteLine("\n=== 6. IComparable и Array.Sort ===");
            BaseRoom[] toSort =
            {
                new LuxuryRoom(313, 11000),
                new EconomyRoom(113, 2100),
                new StandartRoom(213, 5100)
            };
            Array.Sort(toSort);      // сортировка знает только о IComparable<BaseRoom>
            foreach (BaseRoom r in toSort) { Console.WriteLine($"  номер {r.Number}"); }

            Rubles[] amounts = { new Rubles(250, 50), new Rubles(10), new Rubles(500) };
            Array.Sort(amounts);     // IComparable<Rubles> у значимого типа
            foreach (Rubles m in amounts) { Console.WriteLine($"  {m}"); }

            Console.WriteLine($"\nСоздано номеров за программу: {BaseRoom.GetRoomCounter()}");
            Console.WriteLine("=== Конец ===");
        }
    }
}