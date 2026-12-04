using System;

namespace KursVar_2
{
    // Собственные исключения предметной области «Мини-гостиница».

    // Два семейства:
    //   HotelException - Exception - ошибки времени работы (аналог std::runtime_error):
    //                    номер занят, номера нет в отеле и т.п.;

    //   HotelDataException - ArgumentException  - нарушения данных (аналог std::logic_error):
    //      пустое имя гостя, цена <= 0 и т.п.
    //      ArgumentException в .NET - стандартный предок
    //      ошибок "неверный аргумент", он тоже наследник Exception.

    // Имена классов исключений в C# по соглашению заканчиваются на Exception.
    // Ловить нужно от частного типа к общему: компилятор C# сам не даст поставить общий catch
    // раньше частного (ошибка CS0160), в отличие от C++.

    // ======================= Ошибки времени работы =======================

    // Общий предок ошибок времени работы
    public class HotelException : Exception
    {
        public HotelException(string message) : base(message) { }
    }

    // Номер уже занят другим гостем (правило непересечения заселений)
    public class RoomOccupiedException : HotelException
    {
        public RoomOccupiedException(int roomNumber)
            : base($"номер уже занят: {roomNumber}") { }
    }

    // Номер не готов к заселению: статус не «Свободен» (например, «Требуется уборка»)
    public class RoomNotReadyException : HotelException
    {
        public RoomNotReadyException(int roomNumber, string status)
            : base($"номер {roomNumber} не готов к заселению (статус: {status})") { }
    }

    // Выселение из пустого номера
    public class RoomEmptyException : HotelException
    {
        public RoomEmptyException(int roomNumber)
            : base($"в номере {roomNumber} никто не живёт, выселять некого") { }
    }

    // Нарушен минимальный срок проживания (у каждой категории номеров он свой)
    public class MinStayViolationException : HotelException
    {
        // Обработчик знает, на сколько ночей можно повторить запрос
        public int MinNights { get; }

        public MinStayViolationException(int roomNumber, int minNights, int nights)
            : base($"номер {roomNumber}: минимальный срок проживания {minNights} ноч., запрошено {nights}")
        {
            MinNights = minNights;
        }
    }

    // Номер с таким числом уже есть в отеле
    public class DuplicateRoomException : HotelException
    {
        public DuplicateRoomException(int roomNumber)
            : base($"номер {roomNumber} уже есть в фонде отеля") { }
    }

    // Номера с таким числом нет в отеле
    public class RoomNotFoundException : HotelException
    {
        public RoomNotFoundException(int roomNumber)
            : base($"номер {roomNumber} не найден в отеле") { }
    }

    // Гость уже заказывал эту услугу
    public class DuplicateServiceException : HotelException
    {
        public DuplicateServiceException(string guestName, string serviceName)
            : base($"услуга \"{serviceName}\" уже запрошена гостем {guestName}") { }
    }

    // У гостя нет такой услуги (нечего отменять)
    public class ServiceNotFoundException : HotelException
    {
        public ServiceNotFoundException(string guestName, string serviceName)
            : base($"услуга \"{serviceName}\" не найдена в списке гостя {guestName}") { }
    }

    // Услуги нет в прайс-листе отеля: цену посчитать нельзя
    public class UnknownServiceException : HotelException
    {
        public UnknownServiceException(string serviceName)
            : base($"неизвестная услуга: {serviceName}") { }
    }

    // ЛР6: В заселении нет конкретного номера, а свободных номеров не осталось.
    // Бросает Hotel.CheckInGuestToRoom(guest) - версия перегрузки без числа-номера.
    // Это нарушение правила, а не результат поиска: гость пришёл, а селить некуда
    // (в отличие от Hotel.PrintAvailableRooms, где «свободных нет» - обычный ответ)
    public class NoAvailableRoomException : HotelException
    {
        public NoAvailableRoomException(string hotelName)
            : base($"в отеле \"{hotelName}\" нет свободных номеров") { }
    }

    // ======================= Нарушения данных =======================

    // Общий предок нарушений данных
    public class HotelDataException : ArgumentException
    {
        public HotelDataException(string message) : base(message) { }
    }

    // Некорректные данные номера: номер <= 0 или цена <= 0
    public class InvalidRoomDataException : HotelDataException
    {
        public InvalidRoomDataException(int roomNumber, double price)
            : base($"некорректные данные номера: номер={roomNumber}, цена={price}") { }
    }

    // Некорректные данные гостя: пустое имя или паспорт
    public class InvalidGuestDataException : HotelDataException
    {
        public InvalidGuestDataException(string name, string passport)
            : base($"некорректные данные гостя: имя='{name}', паспорт='{passport}'") { }
    }

    // Пустое название отеля
    public class InvalidHotelDataException : HotelDataException
    {
        public InvalidHotelDataException()
            : base("название отеля не может быть пустым") { }
    }

    // Пустое название услуги
    public class InvalidServiceNameException : HotelDataException
    {
        public InvalidServiceNameException()
            : base("название услуги не может быть пустым") { }
    }

    // Некорректное бронирование: пустое имя, номер <= 0, цена <= 0, нет правила отмены
    public class InvalidBookingDataException : HotelDataException
    {
        public InvalidBookingDataException(string reason)
            : base($"некорректное бронирование: {reason}") { }
    }

    // ЛР6: Некорректная денежная сумма: отрицательные рубли или копейки вне 0..99.
    // Бросает конструктор Rubles(рубли, копейки). Это нарушение данных (аналог std::logic_error):
    // в правильной программе такую сумму составить не должны
    public class InvalidMoneyDataException : HotelDataException
    {
        public InvalidMoneyDataException(long rubles, int kopecks)
            : base($"некорректная сумма: рубли={rubles}, копейки={kopecks}") { }
    }
}
