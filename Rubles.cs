using System;

namespace KursVar_2
{
    // лр6: значимый тип «денежная сумма» (аналог класса Rubles из C++-части).

    // Класс показывает приёмы лр 6: перегрузку операторов +, *, ==, !=, <, >, <=, >=
    // (в C# операторы - статические методы), Equals и GetHashCode, IComparable и ToString.
    public readonly struct Rubles : IEquatable<Rubles>, IComparable<Rubles>
    {
        // Сколько копеек в одном рубле: суммы хранятся в копейках
        private const int KOPECKS_PER_RUBLE = 100;

        // Самая крупная допустимая копейка: копеек не бывает больше 99
        private const int MAX_KOPECKS = 99;

        // Сумма в копейках.
        // лр6, аналог friend: модификатор internal открывает член всем классам сборки (проекта),
        // но не внешнему коду. В C++ копейки были закрыты (private), а доступ получала одна
        // функция - friend operator<<. В C# друзей нет, поэтому «для своих» сделан internal:
        // его читает, например, HotelMath.FormatReceipt - функция вне структуры.
        internal long Kopecks { get; }

        // Сумма из рублей и копеек: new Rubles(250, 50) - это 250 руб. 50 коп.
        // Конструктор без параметров у структуры есть всегда: new Rubles() и default(Rubles) - это 0 руб.
        // Бросает InvalidMoneyDataException: рубли < 0 или копейки вне диапазона 0..99
        public Rubles(long rubles, int kopecks = 0)
        {
            if (rubles < 0 || kopecks < 0 || kopecks > MAX_KOPECKS)
            {
                throw new InvalidMoneyDataException(rubles, kopecks);
            }
            Kopecks = rubles * KOPECKS_PER_RUBLE + kopecks;
        }

        // Закрытый конструктор «из копеек» без проверки диапазона: по нему строятся результаты
        // операций и отрицательные значения. Второй параметр - только отличие сигнатуры от
        // публичного конструктора
        private Rubles(long totalKopecks, bool fromKopecks)
        {
            Kopecks = totalKopecks;
        }

        // Сумма прямо из копеек: Rubles.FromKopecks(12050) - это 120 руб. 50 коп.
        // Здесь нет проверки диапазона, поэтому именно так получаются промежуточные
        // и отрицательные значения (например, разность двух сумм)
        public static Rubles FromKopecks(long kopecks)
        {
            return new Rubles(kopecks, true);
        }

        // Мост к ценам из лр 2-5, которые хранятся как double: округляет до копеек
        // (от нуля, как std::llround в C++-части)
        public static Rubles FromAmount(double amount)
        {
            return FromKopecks((long)Math.Round(amount * KOPECKS_PER_RUBLE, MidpointRounding.AwayFromZero));
        }

        /*===== арифметические операторы =====*/
        // В C# операторы - статические методы класса или структуры. Составных операторов отдельно
        // перегружать не нужно и нельзя: «a += b» компилятор разворачивает в «a = a + b», а
        // «a *= 3» - в «a = a * 3». Поэтому здесь только + и * (в C++ были ещё методы += и *=).

        // Сумма двух сумм: fine + deposit
        public static Rubles operator +(Rubles left, Rubles right)
        {
            return FromKopecks(left.Kopecks + right.Kopecks);
        }

        // Сумма, умноженная на число: price * nights
        public static Rubles operator *(Rubles price, int count)
        {
            return FromKopecks(price.Kopecks * count);
        }

        // То же с числом слева: nights * price (оператор симметричен: в C# нужны обе версии,
        // автоматически вторая не появляется)
        public static Rubles operator *(int count, Rubles price)
        {
            return price * count;
        }

        /*=====  сравнение =====*/
        // Операторы == и != перегружаются только парой, как и < с >, <= с >=. Вместе с ними
        // переопределяют Equals и GetHashCode: без этого компилятор выдаёт предупреждение,
        // а коллекции и == считали бы равными разные объекты.
        // Равенство и порядок идут по одному и тому же полю (копейкам), поэтому не противоречат
        // друг другу: равные суммы не бывают «меньше» или «больше».

        public static bool operator ==(Rubles left, Rubles right)
        {
            return left.Kopecks == right.Kopecks;
        }

        public static bool operator !=(Rubles left, Rubles right)
        {
            return !(left == right);
        }

        public static bool operator <(Rubles left, Rubles right)
        {
            return left.Kopecks < right.Kopecks;
        }

        public static bool operator >(Rubles left, Rubles right)
        {
            return left.Kopecks > right.Kopecks;
        }

        public static bool operator <=(Rubles left, Rubles right)
        {
            return left.Kopecks <= right.Kopecks;
        }

        public static bool operator >=(Rubles left, Rubles right)
        {
            return left.Kopecks >= right.Kopecks;
        }

        // Равенство без упаковки (IEquatable<Rubles>): быстрый путь для значимого типа
        public bool Equals(Rubles other)
        {
            return this == other;
        }

        // Равенство с произвольным объектом: другой тип - не равно
        public override bool Equals(object? obj)
        {
            return obj is Rubles other && Equals(other);
        }

        // Равные суммы обязаны давать одинаковый хеш-код (нужно для словарей и множеств)
        public override int GetHashCode()
        {
            return Kopecks.GetHashCode();
        }

        // Упорядочивание (IComparable<Rubles>): < 0 - эта сумма меньше other, 0 - равны, > 0 - больше.
        // Благодаря ему Array.Sort умеет сортировать суммы
        public int CompareTo(Rubles other)
        {
            return Kopecks.CompareTo(other.Kopecks);
        }

        /*===== вывод =====*/
        // В C# вывод в поток делается переопределением ToString() - обычного виртуального метода.
        // Отдельный operator<< и friend, как в C++, не нужны: Console.WriteLine(total) сам вызовет
        // ToString(). Формат: 371,49 руб. (для отрицательной суммы знак минус стоит перед рублями)
        public override string ToString()
        {
            long total = Kopecks < 0 ? -Kopecks : Kopecks;
            string sign = Kopecks < 0 ? "-" : "";
            return $"{sign}{total / KOPECKS_PER_RUBLE},{total % KOPECKS_PER_RUBLE:D2} руб.";
        }

        // Разность сумм: сдача = внесено - сумма счёта.
        // Результат может быть отрицательным — это корректное значение, а не ошибка
        public static Rubles operator -(Rubles left, Rubles right)
            => FromKopecks(left.Kopecks - right.Kopecks);

        // Деление суммы на целое число: скидка 10% = bill / 10, счёт поровну на троих.
        // Бросает ArgumentException при делителе 0
        public static Rubles operator /(Rubles amount, int divisor)
        {
            if (divisor == 0)
            {
                throw new ArgumentException("деление суммы на ноль", nameof(divisor));
            }
            return FromKopecks(amount.Kopecks / divisor);
        }
    }
}
