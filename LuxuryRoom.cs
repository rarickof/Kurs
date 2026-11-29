using System;

namespace KursVar_2
{
    // Номер «Люкс»: в стоимость включены завтрак и парковка, минимальный срок - 2 ночи.
    //Запрет наследования
    //Наследование от BaseRoom и реализация интерфейса IIncludedServices.
    public sealed class LuxuryRoom : BaseRoom, IIncludedServices
    {
        public string Isbn;

        //немедленная инициализация неизменяемого общего значения
        private const int MIN_STAY_NIGHTS = 2;       // минимальный срок проживания (ночей)
        private const double LUXURY_MARKUP = 1.5;    // наценка за премиум-обслуживание
        private string status;

        //Вызов конструктора базового класса
        public LuxuryRoom(int number, double pricePerNight) : base(number, pricePerNight)
        {
            Console.WriteLine($"LuxuryRoom() создан: номер {number} \n");
        }

        // Стоимость = ночи * цена * наценка за премиум-обслуживание.
        // Бросает MinStayViolationException, если ночей меньше двух
        public override double CalculateCost(int nights)
        {
            if (nights < MIN_STAY_NIGHTS)
            {
                throw new MinStayViolationException(Number, MIN_STAY_NIGHTS, nights);
            }
            return (nights * PricePerNight) * LUXURY_MARKUP;
        }

        // Замена: описание номера «Люкс» полностью заменяет описание базового класса
        public override string GetDescription()
        {
            if (_status.Equals("Свободен"))
            {
                status = " Свободен";
            }
            else
            {
                status = " Занят";
            }
            return $"Люксовый номер: {Number}, Статус: {status}";
        }

        // Реализация метода интерфейса IIncludedServices:
        // в стоимость «Люкса» входят завтрак и парковка
        public bool IncludesService(string serviceName) => serviceName == "Завтрак" || serviceName == "Парковка";

        //Проверяет, что obj не равен null.
        //Проверяет, что obj действительно является экземпляром класса 
        //Если проверки прошли, безопасно приводит obj к типу LuxuryRoom и сохраняет в новую переменную other.
        public override bool Equals(object? obj) =>
           obj is LuxuryRoom other && Number == other.Number;//&& сравнение obj и Isbn
        //Метод возвращает хеш-код — целое число, которое представляет объект. Это нужно для быстрой работы хеш-таблиц
        public override int GetHashCode() => Number.GetHashCode();
    }
}