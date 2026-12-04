using System;
using System.Numerics;

namespace KursVar_2
{
    // ЛР6 обобщённый метод с ограничением типа (аналог шаблонной функции Percent из C++).
    // static class: класс только для функций, объекты не создаются.
    public static class HotelMath
    {
        // Какую долю part составляет от whole, в процентах: Percent(3, 12) - это 25.
        // Например, доля занятых номеров: Percent(занято, всего_номеров).

        // Бросает ArgumentException, если whole равно 0 (деление на ноль).

        // Недопустимые вызовы (не компилируются - ограничение INumber<T> не выполнено):
        //   HotelMath.Percent("3", "12");                  // string - не число
        //   HotelMath.Percent(new Rubles(3), new Rubles(12));  // сумма - значимый тип, но не число

        // В отличие от C++, вызов Percent(3, 12.0) скомпилируется: C# при выводе типа выбирает double,
        // потому что int неявно приводится к double.
        public static double Percent<T>(T part, T whole) where T : INumber<T>
        {
            if (whole == T.Zero)
            {
                throw new ArgumentException("Percent: whole == 0");
            }
            return 100.0 * double.CreateChecked(part) / double.CreateChecked(whole);
        }

        // ЛР6, аналог friend: функция внеструктуры Rubles читает её internal-свойство Kopecks.

        public static string FormatReceipt(Rubles amount)
        {
            return $"К оплате: {amount.Kopecks / 100} руб. {amount.Kopecks % 100:D2} коп.";
        }
        // В C++ закрытые копейки читала дружественная функция operator<<, и больше никто.

        // Разница: friend открывает закрытые члены одной функции (или одного класса), которую класс
        // выбрал сам. internal открывает член всем классам сборки сразу: любой класс проекта может
        // прочитать Kopecks, но внешняя сборка - нет.
    }
}
