using System;
using System.Collections.Generic;

namespace KursVar_2
{
    class Program
    {
        // Обычный метод: Func<Rubles, Rubles> примет и его, а не только лямбду
        static Rubles StaffDiscount(Rubles bill) => bill / 2;

        static void Main()
        {

            Console.WriteLine("\n=== 1. Коллекции ===");
            Hotel hotel = new Hotel("Ромашка");
            hotel.AddRoom(new LuxuryRoom(301, 10000));
            hotel.AddRoom(new EconomyRoom(101, 2500));
            hotel.AddRoom(new StandartRoom(201, 5000));
            hotel.AddRoom(new EconomyRoom(102, 2000));

            Console.WriteLine("-- List<BaseRoom>: объекты базового и производного классов --");
            hotel.PrintAvailableRooms();
            Console.WriteLine("-- массив: прайс-лист --");
            hotel.PrintPriceList();

            Console.WriteLine("-- LinkedList<string>: очередь --");
            hotel.AddToWaitlist("Сидорова");
            hotel.AddToWaitlist("Петров");
            hotel.AddToWaitlist("Алексеев");
            hotel.PrintWaitlist();

            Console.WriteLine("-- SortedDictionary: долги по алфавиту --");
            hotel.AddDebt("Петров", new Rubles(120));
            hotel.AddDebt("Иванов", new Rubles(30));
            hotel.AddDebt("Сидорова", new Rubles(15));
            hotel.PrintDebts();
            Console.WriteLine("Всего долгов: " + hotel.TotalDebt());

            Console.WriteLine("-- ReadOnlySpan: одно окно на массив и его часть --");
            Rubles[] deposits = { new Rubles(1000), new Rubles(3000), new Rubles(10000) };
            Console.WriteLine("Total(массив): " + HotelMath.Total(deposits));
            Console.WriteLine("Total(первые 2): " + HotelMath.Total(new ReadOnlySpan<Rubles>(deposits, 0, 2)));

            Console.WriteLine("\n=== 2. Алгоритмы ===");
            hotel.SortRoomsByPrice();
            Console.Write("Sort по цене: ");
            HotelMath.PrintAll(hotel.CollectPrices());

            Console.WriteLine("MinBy: номер " + hotel.FindCheapestRoom().Number
                + ", MaxBy: номер " + hotel.FindDearestRoom().Number);

            hotel.SortRoomsByNumber();
            Console.Write("Sort по номеру (IComparable): ");
            foreach (BaseRoom r in hotel.CollectAvailableRooms()) { Console.Write(r.Number + " "); }
            Console.WriteLine();

            Console.WriteLine("Find (свободный до 3000): номер "
                + hotel.FindAvailableUnderPrice(3000).Number);

            Console.WriteLine("Contains: Петров в очереди? " + hotel.IsInWaitlist("Петров"));
            hotel.RemoveFromWaitlist("Петров");
            Console.WriteLine("после Remove: " + hotel.IsInWaitlist("Петров")
                + ", осталось " + hotel.WaitlistSize);
            hotel.SortWaitlist();
            Console.Write("OrderBy + снимок (ToList): ");
            HotelMath.PrintAll(hotel.ArchiveWaitlist());

            Guest ivanov = new Guest("Иванов", "1234 567890");
            Guest petrov = new Guest("Петров", "9876 543210");
            ivanov.WithService("Завтрак").WithService("Парковка")
                  .WithService("Прачечная").WithService("Такси");
            string[] toCancel = { "Парковка", "Такси" };
            Console.WriteLine("RemoveAll: убрано услуг " + ivanov.CancelServices(toCancel));
            Console.WriteLine(ivanov);

            Console.WriteLine("Any (нужна уборка)? " + hotel.HasRoomsNeedingCleaning());
            hotel.CheckInGuestToRoom(ivanov, 201);
            hotel.CheckInGuestToRoom(petrov, 101);
            petrov.RequestService("Прачечная");
            hotel.CheckOutFromRoom(201);
            hotel.CheckOutFromRoom(101);
            Console.WriteLine("после выезда Any? " + hotel.HasRoomsNeedingCleaning());

            hotel.PrintBill(ivanov, hotel.GetRoom(201), 4);
            hotel.IssueBill(ivanov, hotel.GetRoom(201), 4);
            hotel.IssueBill(petrov, hotel.GetRoom(101), 2);
            hotel.SortBills();
            Console.Write("Счета по возрастанию: ");
            HotelMath.PrintAll(hotel.Bills);
            Console.WriteLine("TotalBills: " + hotel.TotalBills());

            hotel.PayDebt("Иванов", new Rubles(30));
            Console.WriteLine("Убрано погашенных долгов: " + hotel.ClearPaidDebts());
            hotel.PrintDebts();

            Console.WriteLine("\n=== 3. Способы оплаты (abstract record + switch) ===");
            hotel.AddPayment(new CashPayment(new Rubles(20500), new Rubles(21000)));
            hotel.AddPayment(new CardPayment(new Rubles(500), "4421"));
            hotel.AddPayment(new WriteOff("компенсация за неудобства"));
            hotel.PrintPayments();
            Console.WriteLine("Всего денег: " + hotel.TotalPaid());

            CardPayment card = hotel.FindCardPayment();
            Console.WriteLine(card != null ? "Первая оплата картой: *" + card.LastDigits : "Оплат картой не было");

            Rubles rest = hotel.SettleBill("Кузнецов", new Rubles(1000),
                                           new CashPayment(new Rubles(600), new Rubles(600)));
            Console.WriteLine("Остаток в долг: " + rest);
            hotel.PrintDebts();


            Console.WriteLine("\n=== 4-5. Лямбды и захват переменной ===");
            hotel.PrintPaidServices(ivanov, hotel.GetRoom(201));
            Console.Write("Должники больше 100 руб.: ");
            HotelMath.PrintAll(hotel.CollectDebtorNames(new Rubles(100)));

            // В C# лямбда захватывает саму переменную (как [&] в C++),
            // но без риска повиснуть: переменная живёт, пока жива лямбда
            List<double> prices = hotel.CollectPrices();
            double budget = 3000.0;
            Func<double, bool> fitsBudget = price => price <= budget;

            Console.WriteLine("Бюджет " + budget + ": подходит " + prices.Count(fitsBudget));
            budget = 12000.0;
            Console.WriteLine("Бюджет " + budget + ": подходит " + prices.Count(fitsBudget)
                + "  <- лямбда видит новое значение");

            // Захват this в методе класса — неявный
            Console.WriteLine("Порог " + hotel.GetDebtLimit() + ": должников " + hotel.CountDebtorsOverLimit());
            hotel.SetDebtLimit(new Rubles(100));
            Console.WriteLine("Порог " + hotel.GetDebtLimit() + ": должников " + hotel.CountDebtorsOverLimit());

            Console.WriteLine("\n=== 6. Func<Rubles, Rubles> в поле ===");
            Rubles bill = new Rubles(20500);
            DiscountCalculator calculator = new DiscountCalculator(b => new Rubles());
            Console.WriteLine("Без скидки:     " + calculator.DiscountFor(bill) + " -> " + calculator.TotalFor(bill));

            calculator.SetRule(b => b / 10);
            Console.WriteLine("Гость 10%:      " + calculator.DiscountFor(bill) + " -> " + calculator.TotalFor(bill));

            calculator.SetRule(b => { Rubles fifth = b / 5; Rubles cap = new Rubles(5000); return fifth < cap ? fifth : cap; });
            Console.WriteLine("Промо 20%<=5000:" + calculator.DiscountFor(bill) + " -> " + calculator.TotalFor(bill));

            int percent = 15;
            calculator.SetRule(b => b * percent / 100);
            Console.WriteLine("Лояльность 15%: " + calculator.DiscountFor(bill));
            percent = 25;   // лямбда в поле видит изменение — в C++ так делать нельзя!
            Console.WriteLine("Лояльность 25%: " + calculator.DiscountFor(bill));

            calculator.SetRule(StaffDiscount);
            Console.WriteLine("Сотруднику 50%: " + calculator.DiscountFor(bill));

            Console.WriteLine("\n=== 7. PrintAll<T> на разных коллекциях ===");
            Console.Write("LinkedList<string>: "); HotelMath.PrintAll(hotel.ArchiveWaitlist());
            Console.Write("List<double>: "); HotelMath.PrintAll(hotel.CollectPrices());
            Console.Write("List<Rubles>: "); HotelMath.PrintAll(hotel.Bills);

            Console.WriteLine("\nСоздано номеров: " + BaseRoom.GetRoomCounter());
            Console.WriteLine("=== Конец ===");
        }
    }
}