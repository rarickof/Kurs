using System;

namespace KursVar_2
{
    // Гость гостиницы: имя, паспорт и список заказанных дополнительных услуг.
    // Список услуг - динамический массив, который расширяется автоматически.
    public class Guest
    {
        private string _name;
        private string _passport;
        private string[] _requestedServices;
        private int _servicesCount;       // Сколько услуг сейчас в массиве
        private int _servicesCapacity;    // На сколько элементов выделена память

        private const int INITIAL_CAPACITY = 5; // Начальная ёмкость динамического массива


        // Проверка правил предметной области для данных гостя.
        // нарушение правила - исключение InvalidGuestDataException
        private static void ValidateData(string name, string passport)
        {
            if (String.IsNullOrEmpty(name) || String.IsNullOrEmpty(passport))
            {
                throw new InvalidGuestDataException(name, passport);
            }
        }

        // Конструктор с параметрами.
        // Бросает InvalidGuestDataException, если имя или паспорт пустые:
        // гость с неверными данными не создаётся
        public Guest(string name, string passport)
        {
            ValidateData(name, passport);

            _name = name;
            _passport = passport;
            _requestedServices = new string[INITIAL_CAPACITY];
            _servicesCount = 0;
            _servicesCapacity = INITIAL_CAPACITY;
        }
        // Глубокая копия: новый объект с собственным массивом услуг
        public Guest DeepCopy()
        {
            // поверхностная копия всех полей
            var copy = (Guest)MemberwiseClone();

            // новый пустой массив для копии
            copy._requestedServices = new string[_servicesCapacity];
            // копирование из старого массива в новый
            for (int i = 0; i < _servicesCount; i++)
            {
                copy._requestedServices[i] = _requestedServices[i];
            }

            return copy;
        }

        // Увеличение ёмкости массива в 2 раза
        private void ResizeArray()
        {
            int newCapacity = _servicesCapacity * 2;
            string[] newArray = new string[newCapacity];

            // Старые элементы в новый массив
            for (int i = 0; i < _servicesCount; i++)
            {
                newArray[i] = _requestedServices[i];
            }

            _requestedServices = newArray;
            _servicesCapacity = newCapacity;

            Console.WriteLine(" Массив услуг расширен до {0} элементов.", _servicesCapacity);
        }

        // вывод информации: имя, паспорт и список услуг одной строкой
        public override string ToString()
        {
            string services = "нет"; // Значение по умолчанию

            if (_servicesCount > 0)
            {
                services = _requestedServices[0];
                for (int i = 1; i < _servicesCount; i++)
                {
                    services += ", " + _requestedServices[i];
                }
            }

            return $"Гость: {_name} | Паспорт: {_passport} | Услуги: {services}";

        }

        // запрос услуги: добавляет услугу в список гостя; при нехватке места расширяет массив.
        // Бросает InvalidServiceNameException (пустое название) и DuplicateServiceException
        // (услуга уже заказана). Все проверки - до изменения списка (строгая гарантия)
        public void RequestService(string serviceName)
        {
            if (String.IsNullOrEmpty(serviceName))
            {
                throw new InvalidServiceNameException();
            }

            // Проверка: нет дубликатов
            for (int i = 0; i < _servicesCount; i++)
            {
                if (_requestedServices[i] == serviceName)
                {
                    throw new DuplicateServiceException(_name, serviceName);
                }
            }

            // Если массив заполнен — расширение
            if (_servicesCount >= _servicesCapacity)
            {
                ResizeArray();
            }

            // Добавление строки в конец массива
            _requestedServices[_servicesCount] = serviceName;
            ++_servicesCount;

            Console.WriteLine(" Гость {0} запросил услугу {1}.", _name, serviceName);
        }

        // Добавляет услугу и возвращает самого гостя (this): можно писать цепочкой
        // guest.WithService("Завтрак").WithService("Парковка")
        public Guest WithService(string serviceName)
        {
            RequestService(serviceName);
            return this;
        }

        /*===== ЛР6 зад. 1: перегрузка методов =====*/
        // Два метода CancelService с одним именем и разными параметрами. Компилятор выбирает версию
        // при сборке по типу аргумента: CancelService("Завтрак") - версия 1 (строка),

        // CancelService(0) - версия 2 (число). 
        // Тип возвращаемого значения в выборе версии не участвует.

        // Версия 1: отмена услуги по названию: удаляет услугу из списка, сдвигая остальные влево.
        // Бросает ServiceNotFoundException, если такой услуги у гостя нет
        public void CancelService(string serviceName)
        {
            // Поиск услуги в массиве
            for (int i = 0; i < _servicesCount; i++)
            {
                if (_requestedServices[i] == serviceName)
                {
                    RemoveServiceAt(i);
                    Console.WriteLine(" Гость {0} отменил услугу {1}.", _name, serviceName);
                    return;
                }
            }

            // Проверка: услуга должна существовать
            throw new ServiceNotFoundException(_name, serviceName);
        }

        // Версия 2: отмена услуги по позиции в списке (позицию можно узнать через GetService).
        // Бросает ArgumentOutOfRangeException при неверном индексе
        public void CancelService(int index)
        {
            if (index < 0 || index >= _servicesCount)
            {
                throw new ArgumentOutOfRangeException(nameof(index), index, "индекс услуги вне диапазона");
            }

            string serviceName = _requestedServices[index];   // имя запоминаем до удаления
            RemoveServiceAt(index);
            Console.WriteLine(" Гость {0} отменил услугу {1} (позиция {2}).", _name, serviceName, index);
        }

        // Общая часть обеих версий CancelService (код записан в одном месте, а не дважды):
        // убирает услугу с позиции index - сдвигает следующие элементы влево, уменьшает счётчик
        // и очищает последнюю ячейку. Индекс не проверяет - это делают вызывающие методы
        private void RemoveServiceAt(int index)
        {
            for (int i = index; i < _servicesCount - 1; i++)
            {
                _requestedServices[i] = _requestedServices[i + 1];
            }

            --_servicesCount;
            _requestedServices[_servicesCount] = "";
        }

        // Название услуги по её позиции в списке
        // Бросает ArgumentOutOfRangeException при неверном индексе
        public string GetService(int index)
        {
            if (index < 0 || index >= _servicesCount)
            {
                throw new ArgumentOutOfRangeException(nameof(index), index, "индекс услуги вне диапазона");
            }
            return _requestedServices[index];
        }

        // Свойства
        public string Name
        { get { return _name; } }

        public string Passport
        {  get { return _passport; } }

        public int ServicesCount
        {  get { return _servicesCount; } }
    }
}