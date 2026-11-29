using System;

namespace KursVar_2
{
    // Эконом-номер: самая дешёвая категория, услуги в стоимость не включены.
    // Наследуется только от BaseRoom: интерфейс IIncludedServices не реализует
    public class EconomyRoom : BaseRoom
    {
        // Минимальный срок проживания (ночей)
        private const int MIN_STAY_NIGHTS = 1;

        //Вызов конструктора базового класса
        public EconomyRoom(int number, double pricePerNight) : base(number, pricePerNight)
        {
            Console.WriteLine($"EconomyRoom() создан: номер {number} \n");
        }

        //переопределение — предоставления в производном классе новой реализации метода,
        //свойства, индексатора или события, которые уже есть в базовом классе.
        // Стоимость = ночи * цена за ночь.
        // Бросает MinStayViolationException, если ночей меньше минимального срока
        public override double CalculateCost(int nights)
        {
            if (nights < MIN_STAY_NIGHTS)
            {
                throw new MinStayViolationException(Number, MIN_STAY_NIGHTS, nights);
            }
            return nights * PricePerNight;
        }

        // Описание номера: описание базового класса плюс категория (дополнение)
        public override string GetDescription() => $"{base.GetDescription()}, категория: Эконом";

        // Раннее связывание: метод скрывает BaseRoom.GetKind словом new, а не переопределяет
        // Через переменную EconomyRoom вызовется эта версия,
        // через переменную BaseRoom - версия базы.
        public new string GetKind() => " эконом-номер";
    }
}

