using System;

namespace KursVar_2
{
    // Стандартный номер: в стоимость включён завтрак.
    // Наследование от абстрактного класса BaseRoom и реализация интерфейса
    public class StandartRoom : BaseRoom, IIncludedServices
    {
        // Минимальный срок проживания (ночей)
        private const int MIN_STAY_NIGHTS = 1;

        //Вызов конструктора базового класса
        public StandartRoom(int number, double pricePerNight) : base(number, pricePerNight)
        {
            Console.WriteLine($"StandartRoom() создан: номер {number} \n");
        }

        // Стоимость = ночи * цена за ночь (завтрак уже включён в стоимость).
        // Бросает MinStayViolationException, если ночей меньше минимального срока
        public override double CalculateCost(int nights)
        {
            if (nights < MIN_STAY_NIGHTS)
            {
                throw new MinStayViolationException(Number, MIN_STAY_NIGHTS, nights);
            }
            return nights * PricePerNight;
        }

        // Описание номера: описание базового класса плюс категория
        public override string GetDescription() => $"{base.GetDescription()}, категория: Стандарт";

        // Реализация метода интерфейса IIncludedServices:
        // в стоимость Стандарта входит завтрак
        public bool IncludesService(string serviceName) => serviceName == "Завтрак";
    }
}
