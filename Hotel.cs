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
        public void CheckInGuestToRoom(Guest guest, int roomNumber) => GetRoom(roomNumber).CheckIn(guest);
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

        // Работа через ИНТЕРФЕЙС: какой класс номера за ним — неизвестно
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

        public double FormBill(Guest guest, BaseRoom room, int nights)
        {
            double sum = room.CalculateCost(nights);   // виртуальный метод — позднее связывание
            for (int i = 0; i < guest.ServicesCount; ++i)
            {
                sum += ServicePriceFor(room, guest.GetService(i));
            }
            return sum;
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

        // Свойства
        public string Name
        {  get { return _name; } }

        public int RoomCount
        { get { return _roomsCount; } }
    }
}