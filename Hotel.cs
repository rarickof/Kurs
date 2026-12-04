using System;

namespace KursVar_2
{
    public class Hotel
    {
        private string _name;
        private BaseRoom[] _rooms;
        private int _roomsCount;       // Сколько номеров сейчас в массиве
        private int _roomsCapacity;    // На сколько элементов выделена память
        private const int INITIAL_CAPACITY = 5;

        // Конструктор с параметрами
        public Hotel(string name)
        {
            if (string.IsNullOrEmpty(name))
            {
                throw new InvalidHotelDataException();   // было: _name = "Без названия"
            }
            _name = name;
            _rooms = new BaseRoom[INITIAL_CAPACITY];
            _roomsCapacity = INITIAL_CAPACITY;
            _roomsCount = 0;
        }

        // принимает текущий номер через this
        public void RegisterRoom(BaseRoom room)
        {
            Console.WriteLine($" Отель {_name} зарегистрировал номер {room.Number}");
        }

        // Увеличение ёмкости массива в 2 раза
        private void ResizeArray()
        {
            int newCapacity = _roomsCapacity * 2;
            BaseRoom[] newArray = new BaseRoom[newCapacity];

            // Копируем старые номера в новый массив
            for (int i = 0; i < _roomsCount; ++i)
            {
                newArray[i] = _rooms[i];
            }

            _rooms = newArray;
            _roomsCapacity = newCapacity;

            Console.WriteLine($" Массив номеров расширен до {_roomsCapacity} элементов.");
        }

        // проверка существования номера
        private bool RoomExists(int roomNumber)
        {
            for (int i = 0; i < _roomsCount; ++i)
            {
                if (_rooms[i].Number == roomNumber)
                {
                    return true;
                }
            }
            return false;
        }

        // 1: Добавление номера
        public void AddRoom(BaseRoom room)
        {
            if (room == null)
            {
                throw new ArgumentNullException(nameof(room), "нельзя добавить в отель пустой номер");
            }
            if (RoomExists(room.Number))
            {
                throw new DuplicateRoomException(room.Number);   // было: WriteLine + return
            }

            if (_roomsCount >= _roomsCapacity)
            {
                ResizeArray();
            }

            // Добавление номера в конец массива
            _rooms[_roomsCount] = room;
            ++_roomsCount;

            Console.WriteLine(" Номер {0} успешно добавлен в отель {1}\".\n", room.Number, _name);
        }

        // 2: Печать свободных номеров
        public void PrintAvailableRooms()
        {
            Console.WriteLine(" === Свободные номера в отеле \" {0} \" ===\n", _name);
            bool found = false;

            for (int i = 0; i < _roomsCount; ++i)
            {
                if (_rooms[i].IsAvailable())
                {
                    Console.WriteLine(_rooms[i].ToString());
                    found = true;
                }
            }

            if (!found)
            {
                Console.WriteLine(" Свободных номеров нет.\n");
            }
            Console.WriteLine("=========================================\n");
        }

        // Поиск номера или исключение; исключения CheckIn/CheckOut летят дальше к вызывающему коду
        public BaseRoom GetRoom(int roomNumber)
        {
            for (int i = 0; i < _roomsCount; ++i)
            {
                if (_rooms[i].Number == roomNumber)
                {
                    return _rooms[i];
                }
            }
            throw new RoomNotFoundException(roomNumber);
        }


        /*===== ЛР6 перегрузка методов =====*/

        // Версия 1: заселение в номер с заданным числом.
        // Бросает RoomNotFoundException, а также исключения BaseRoom.CheckIn
        // (RoomOccupiedException, RoomNotReadyException): исключение пролетает сквозь Hotel
        // к вызывающему коду
        public void CheckInGuestToRoom(Guest guest, int roomNumber) => GetRoom(roomNumber).CheckIn(guest);

        // Версия 2: номер не задан - гость заселяется в первый свободный.
        // Бросает NoAvailableRoomException, если свободных номеров нет
        public void CheckInGuestToRoom(Guest guest)
        {
            for (int i = 0; i < _roomsCount; ++i)
            {
                if (_rooms[i].IsAvailable())
                {
                    _rooms[i].CheckIn(guest);   // исключения CheckIn летят дальше к вызывающему коду
                    return;
                }
            }

            // Заселить некуда: гость пришёл, а места нет - нарушение правила, а не обычный результат
            // поиска (в отличие от PrintAvailableRooms, где «свободных нет» - обычный ответ)
            throw new NoAvailableRoomException(_name);
        }

        // Выселяет гостя из номера по числу. Бросает RoomNotFoundException и RoomEmptyException
        public void CheckOutFromRoom(int roomNumber) => GetRoom(roomNumber).CheckOut();
        // Прайс-лист отеля: услуги предоставляет гостиница, а не номер
        public static double BaseServicePrice(string serviceName)
        {
            switch (serviceName)
            {
                case "Завтрак": return 300.0;
                case "Парковка": return 200.0;
                case "Прачечная": return 500.0;
                case "Такси": return 700.0;
                default: throw new UnknownServiceException(serviceName);
            }
        }

        // Работа через интерфейс: какой класс номера за ним — неизвестно
        public static double PriceUnderTariff(IIncludedServices tariff, string serviceName)
        {
            if (tariff.IncludesService(serviceName))
            {
                return 0.0;                       // входит в тариф — платить не нужно
            }
            return BaseServicePrice(serviceName);
        }

        // Проверка типа во время выполнения: is (аналог dynamic_cast в C++)
        public double ServicePriceFor(BaseRoom room, string serviceName)
        {
            if (room is IIncludedServices tariff)
            {
                return PriceUnderTariff(tariff, serviceName);
            }
            return BaseServicePrice(serviceName);  // Эконом интерфейса не реализует
        }

        // ЛР6 перегруженный расчёт счёта.

        // Версия 1: номер передан объектом.
        // Полная стоимость проживания гостя в номере на nights ночей с учётом заказанных услуг.
        // Бросает MinStayViolationException (срок меньше минимального) и UnknownServiceException
        public double FormBill(Guest guest, BaseRoom room, int nights)
        {
            double sum = room.CalculateCost(nights);   // виртуальный метод — позднее связывание
            for (int i = 0; i < guest.ServicesCount; ++i)
            {
                sum += ServicePriceFor(room, guest.GetService(i));
            }
            return sum;
        }

        // Версия 2: администратору известно только число-номер комнаты.

        // Находит номер в отеле и передаёт работу версии 1 (правило расчёта записано в одном месте).
        // Вызов FormBill(guest, 201, 4) выбирает эту версию, потому что 201 - это int,
        // а FormBill(guest, room, 4) - версию 1: выбор по типу второго аргумента.
        // Бросает RoomNotFoundException, если номера нет
        public double FormBill(Guest guest, int roomNumber, int nights)
        {
            return FormBill(guest, GetRoom(roomNumber), nights);   // GetRoom бросит RoomNotFoundException
        }

        public void PrintBill(Guest guest, BaseRoom room, int nights)
        {
            // Итог считается ДО вывода: при исключении на экране не остаётся half-счёта
            double total = FormBill(guest, room, nights);
            Console.WriteLine($"--- Счёт: номер {room.Number}, {nights} ноч. ---");
            Console.WriteLine($"  Проживание: {room.CalculateCost(nights)}");
            for (int i = 0; i < guest.ServicesCount; ++i)
            {
                string service = guest.GetService(i);
                Console.WriteLine($"  {service}: {ServicePriceFor(room, service)}");
            }
            Console.WriteLine($"  Итого: {total}");
        }

        // ЛР6: сколько номеров свободно для заселения (обычный результат проверки, не ошибка).
        // Вместе со свойством RoomCount даёт данные для обобщённого метода HotelMath.Percent:
        // доля занятых номеров - HotelMath.Percent(RoomCount - CountAvailable(), RoomCount)
        public int CountAvailable()
        {
            int count = 0;
            for (int i = 0; i < _roomsCount; ++i)
            {
                if (_rooms[i].IsAvailable())
                {
                    ++count;
                }
            }
            return count;
        }

        // Свойства
        public string Name
        {  get { return _name; } }

        public int RoomCount
        { get { return _roomsCount; } }
    }
}
