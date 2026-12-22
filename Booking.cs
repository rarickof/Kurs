using System;

namespace KursVar_2
{
    // Бронирование номера гостем.
    // Класс конфигурируется объектом поведения: правило расчёта штрафа за отмену
    // хранится в поле типа интерфейса ICancellationPolicy.
    public class Booking
    {
        private string _guestName;                // Имя гостя
        private int _roomNumber;                  // Номер забронированной комнаты
        private double _nightPrice;               // Стоимость одной ночи
        private ICancellationPolicy _policy;      // Объект поведения

        // Создаёт бронирование с заданным правилом отмены (статическое конфигурирование).
        // Бросает InvalidBookingDataException: пустое имя, номер <= 0,
        // цена <= 0 или пустое правило. Объект с неверными данными не создаётся
        public Booking(string guestName, int roomNumber, double nightPrice, ICancellationPolicy policy)
        {
            if (String.IsNullOrEmpty(guestName))
            {
                throw new InvalidBookingDataException("имя гостя не может быть пустым");
            }
            if (roomNumber <= 0)
            {
                throw new InvalidBookingDataException("номер комнаты должен быть > 0");
            }
            if (nightPrice <= 0.0)
            {
                throw new InvalidBookingDataException("цена ночи должна быть > 0");
            }
            if (policy == null)
            {
                throw new InvalidBookingDataException("не задано правило отмены");
            }

            _guestName = guestName;
            _roomNumber = roomNumber;
            _nightPrice = nightPrice;
            _policy = policy;

            Console.WriteLine("Booking() создано: гость {0}, номер {1}", _guestName, _roomNumber);
        }

        // Динамическое конфигурирование: правило отмены можно заменить во время работы.
        // Старое правило перестаёт использоваться (его освободит сборщик мусора).
        // Бросает InvalidBookingDataException, если новое правило пустое:
        // проверка идёт до изменения, поэтому при ошибке остаётся прежнее правило
        public ICancellationPolicy Policy
        {
            get 
            { 
                return _policy; 
            }
            set
            {
                if (value == null)
                {
                    throw new InvalidBookingDataException("не задано правило отмены");
                }
                _policy = value;
            }
        }

        // Считает штраф за отмену за hoursBeforeArrival часов до заезда;
        // расчёт поручается текущему объекту поведения.
        // Бросает InvalidBookingDataException, если отмена запрошена после заезда (часы < 0)
        public double CancellationPenalty(int hoursBeforeArrival)
        {
            if (hoursBeforeArrival < 0)
            {
                throw new InvalidBookingDataException("отмена возможна только до заезда");
            }
            return _policy.PenaltyFor(hoursBeforeArrival, _nightPrice);
        }

        /*=============Свойства (для списка броней в консоли)=============*/

        // Имя гостя брони
        public string GuestName => _guestName;

        // Число-номер забронированной комнаты
        public int RoomNumber => _roomNumber;

        // Цена одной ночи
        public double NightPrice => _nightPrice;
    }
}
