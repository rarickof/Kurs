using System;
using System.Collections.Generic;
using System.Linq;

namespace KursVar_2
{
    // Гость гостиницы: имя, паспорт и список заказанных услуг.
    public class Guest
    {
        private string _name;
        private string _passport;

        // ЛР7: List<string> вместо ручного массива.
        // Поля _servicesCount, _servicesCapacity и метод ResizeArray больше не нужны:
        // Count и Add их заменяют, память List расширяет сам
        private List<string> _requestedServices = new List<string>();

        private static void ValidateData(string name, string passport)
        {
            if (string.IsNullOrEmpty(name) || string.IsNullOrEmpty(passport))
            {
                throw new InvalidGuestDataException(name, passport);
            }
        }

        public Guest(string name, string passport)
        {
            ValidateData(name, passport);
            _name = name;
            _passport = passport;
        }

        // Глубокая копия (ЛР 4): MemberwiseClone копирует ссылку на список,
        // поэтому список создаём свой — иначе копия делила бы услуги с оригиналом
        public Guest DeepCopy()
        {
            Guest copy = (Guest)MemberwiseClone();
            copy._requestedServices = new List<string>(_requestedServices);
            return copy;
        }

        public override string ToString()
        {
            string services = _requestedServices.Count == 0
                ? "нет"
                : string.Join(", ", _requestedServices);
            return $"Гость: {_name} | Паспорт: {_passport} | Услуги: {services}";
        }

        // Бросает InvalidServiceNameException и DuplicateServiceException.
        // Все проверки — до изменения списка (строгая гарантия)
        public void RequestService(string serviceName)
        {
            if (string.IsNullOrEmpty(serviceName))
            {
                throw new InvalidServiceNameException();
            }
            // Contains — аналог std::ranges::find: ищет элемент, равный заданному
            if (_requestedServices.Contains(serviceName))
            {
                throw new DuplicateServiceException(_name, serviceName);
            }
            _requestedServices.Add(serviceName);
            Console.WriteLine(" Гость {0} запросил услугу {1}.", _name, serviceName);
        }

        /*===== ЛР6: перегрузка методов =====*/

        // Версия 1: по названию. Remove сам сдвигает хвост — аналог find + erase
        public void CancelService(string serviceName)
        {
            if (!_requestedServices.Remove(serviceName))
            {
                throw new ServiceNotFoundException(_name, serviceName);
            }
            Console.WriteLine(" Гость {0} отменил услугу {1}.", _name, serviceName);
        }

        // Версия 2: по позиции в списке
        public void CancelService(int index)
        {
            if (index < 0 || index >= _requestedServices.Count)
            {
                throw new ArgumentOutOfRangeException(nameof(index), index, "индекс услуги вне диапазона");
            }
            string serviceName = _requestedServices[index];
            _requestedServices.RemoveAt(index);
            Console.WriteLine(" Гость {0} отменил услугу {1} (позиция {2}).", _name, serviceName, index);
        }

        // ЛР7: отмена сразу нескольких услуг.
        // RemoveAll — аналог remove_if + erase, но одной функцией:
        // в C++ алгоритм только переставляет элементы, а хвост убирает erase
        public int CancelServices(ReadOnlySpan<string> serviceNames)
        {
            // ReadOnlySpan — ref-like тип: захватить его лямбдой нельзя (CS9108).
            // Поэтому названия копируются в обычный массив, а лямбда работает уже с ним
            string[] names = serviceNames.ToArray();

            int sizeBefore = _requestedServices.Count;
            // RemoveAll — аналог идиомы remove_if + erase, но одной функцией
            _requestedServices.RemoveAll(service => names.Contains(service));
            int removed = sizeBefore - _requestedServices.Count;
            if (removed > 0)
            {
                Console.WriteLine(" Гость {0} отменил услуг: {1}.", _name, removed);
            }
            return removed;
        }

        // Поиск в span: у ReadOnlySpan нет методов поиска из списка памятки,
        // поэтому обычный обход. Лямбда выше захватывает serviceNames — «окно»,
        // оно живёт только внутри этого вызова
        private static bool ContainsName(ReadOnlySpan<string> names, string value)
        {
            foreach (string name in names)
            {
                if (name == value)
                {
                    return true;
                }
            }
            return false;
        }

        // Цепочка вызовов через возврат this
        public Guest WithService(string serviceName)
        {
            RequestService(serviceName);
            return this;
        }

        public string GetService(int index)
        {
            if (index < 0 || index >= _requestedServices.Count)
            {
                throw new ArgumentOutOfRangeException(nameof(index), index, "индекс услуги вне диапазона");
            }
            return _requestedServices[index];
        }

        // ЛР7: доступ ко всему списку только для чтения — для Where/Select.
        // Аналог const std::vector<std::string>& из C++
        public IReadOnlyList<string> GetServices() => _requestedServices;

        public string Name => _name;
        public string Passport => _passport;
        public int ServicesCount => _requestedServices.Count;
    }
}