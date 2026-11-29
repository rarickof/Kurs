using System;

namespace KursVar_2
{
    // Абстрактный базовый класс номера гостиницы. Наследники: EconomyRoom, StandartRoom, LuxuryRoom.
    // Управляет жизненным циклом номера: "Свободен" -> "Занят" -> "Требуется уборка".

    // BaseRoom не реализует интерфейс IIncludedServices: его реализуют только те
    // категории, которые включают услуги в тариф (StandartRoom и LuxuryRoom). В C# класс может
    // наследоваться только от одного класса, но реализовывать сколько угодно интерфейсов:
    // class StandartRoom : BaseRoom, IIncludedServices.

    public abstract class BaseRoom : IComparable<BaseRoom>
    {
        private int _number;                    // Номер комнаты
        private double _pricePerNight;          // Стоимость за ночь
        private Guest _currentGuest;           // АГРЕГАЦИЯ: ссылка на гостя (null, если номер пуст)
        protected string _status;               // "Свободен" | "Занят" | "Требуется уборка"
        //Статическое поле создается в единственном экземпляре и разделяется между всеми объектами класса.
        private static int _roomCounter = 0;// Счётчик созданных номеров.

        // Проверка правил предметной области для данных номера.
        // нарушение - исключение InvalidRoomDataException
        private static void ValidateRoomData(int number, double pricePerNight)
        {
            if (number <= 0 || pricePerNight <= 0.0)
            {
                throw new InvalidRoomDataException(number, pricePerNight);
            }
        }

        // Виртуальный метод — наследники могут переопределить через override
        // позволить производным классам переопределить их реализацию
        // Текстовое описание номера (позднее связывание: версия выбирается по настоящему типу объекта)
        public virtual string GetDescription()
        {
            return $"Номер  {_number}, цена: {_pricePerNight}, статус: {_status}";
        }

        // abstract метод — чисто виртуальный.Наследники обязаны реализовать.
        // Стоимость проживания за nights ночей; у каждой категории своя формула
        // Наследники бросают MinStayViolationException, если срок меньше минимального
        public abstract double CalculateCost(int nights);

        // Конструктор с параметрами.
        // Бросает InvalidRoomDataException вместо создания "номера 0" со значениями
        // по умолчанию: объект с неверными данными не появляется вовсе, а счётчик не увеличивается
        public BaseRoom(int number, double pricePerNight)
        {
            ValidateRoomData(number, pricePerNight);

            _number = number;
            _pricePerNight = pricePerNight;
            _status = "Свободен";
            _currentGuest = null;
            _roomCounter++;
        }

        //Статический метод можно вызвать, не создавая объект этого класса. Он принадлежит классу целиком.
        // Сколько номеров создано за время работы программы
        public static int GetRoomCounter()
        {
            return _roomCounter;
        }

        // Передача текущего объекта другому объекту через this
        public void ReportTo(Hotel hotel)
        {
            hotel.RegisterRoom(this);
        }

        // Заселение гостя: запоминает гостя и меняет статус на "Занят".
        // Бросает ArgumentException (гость не задан), RoomOccupiedException (номер занят),
        // RoomNotReadyException (статус не "Свободен"). Все проверки идут до изменения состояния,
        // поэтому при исключении номер остаётся прежним (строгая гарантия)
        public void CheckIn(Guest guest)
        {
            // проверка входящего параметра
            if (guest == null)
            {
                throw new ArgumentException($"попытка заселить несуществующего гостя в номер {_number}");
            }

            // проверка не занят ли номер (правило непересечения)
            if (_currentGuest != null)
            {
                throw new RoomOccupiedException(_number);
            }

            // проверка статуса номера (правило готовности номера)
            if (_status != "Свободен")
            {
                throw new RoomNotReadyException(_number, _status);
            }

            _currentGuest = guest;  // Агрегация: сохранение ссылки
            _status = "Занят";      // Смена состояния
            Console.WriteLine(" Гость {0} заселён в номер {1}.", guest.Name, _number);
        }

        // Выселение гостя: номер переходит в состояние "Требуется уборка".
        // Бросает RoomEmptyException, если в номере никто не живёт
        public void CheckOut()
        {
            // Проверка: в номере должен кто-то жить
            if (_currentGuest == null)
            {
                throw new RoomEmptyException(_number);
            }

            // Запоминание имени
            string guestName = _currentGuest.Name;
            _currentGuest = null; // Обрывание агрегации
            // Жизненный цикл: после выезда номер переходит в состояние "Требуется уборка"
            _status = "Требуется уборка";

            Console.WriteLine(" Гость {0} выехал из номера {1}. Номер требует уборки.", guestName, _number);
        }

        // Вывод информации: номер, цена, статус и имя жильца (если есть)
        public override string ToString()
        {
            // Базовая строка
            string result = $"Номер: {_number} | Цена: {_pricePerNight} руб./ночь | Статус: {_status}";

            // Проверка номера на гостя
            if (_currentGuest != null)
            {
                // Если гость есть, дополнение информацией о нем в конец строки
                result += $" | Гость: {_currentGuest.Name}";
            }
            return result;
        }

        // Проверка доступности: номер свободен и в нём нет жильца (обычный результат, не ошибка)
        public bool IsAvailable()
        {
            return (_status == "Свободен" && _currentGuest == null);
        }

        // Сравнение номеров по числу-номеру комнаты.
        // Результат: < 0 - этот номер меньше other, 0 - равны, > 0 - больше.
        public int CompareTo(BaseRoom? other)
        {
            if (other == null)
            {
                return 1;
            }
            return _number.CompareTo(other._number);
        }

        // Нeвиртуальный метод - раннее связывание: версия выбирается при компиляции
        // по типу переменной. Через переменную типа BaseRoom всегда вызовется эта версия, даже если
        // объект на самом деле EconomyRoom (скрывающий метод словом new, а не переопределяет)
        public string GetKind()
        {
            return " номер гостиницы";
        }

        // Свойства
        public int Number
        { get { return _number; } }

        public double PricePerNight
        { get { return _pricePerNight; } }

        public string Status
        { get { return _status; } }

        public Guest CurrentGuest
        { get { return _currentGuest; } }
    }
}

