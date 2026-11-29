namespace KursVar_2
{
    // Реализации объекта поведения «правило отмены брони».
    // sealed - запрет наследования

    // Стандарт: бесплатно не позднее чем за 48 ч, иначе - полная стоимость ночи
    public sealed class StandardCancellation : ICancellationPolicy
    {
        private const int FREE_CANCEL_HOURS = 48;

        // Возвращает 0, если до заезда осталось не меньше 48 ч, иначе цену одной ночи
        public double PenaltyFor(int hoursBeforeArrival, double nightPrice)
        {
            return hoursBeforeArrival >= FREE_CANCEL_HOURS ? 0.0 : nightPrice;
        }
    }

    // Эконом: бесплатно не позднее чем за 24 ч, иначе - половина стоимости ночи
    public sealed class EconomyCancellation : ICancellationPolicy
    {
        private const int FREE_CANCEL_HOURS = 24;
        private const double HALF_COST_OF_NIGHT = 0.5;

        // Возвращает 0, если до заезда осталось не меньше 24 ч, иначе половину цены ночи
        public double PenaltyFor(int hoursBeforeArrival, double nightPrice)
        {
            return hoursBeforeArrival >= FREE_CANCEL_HOURS ? 0.0 : nightPrice * HALF_COST_OF_NIGHT;
        }
    }

    // Промо-акция: отмена бесплатна в любой момент
    public sealed class FreeCancellation : ICancellationPolicy
    {
        // Штраф всегда 0 (аргументы не нужны)
        public double PenaltyFor(int hoursBeforeArrival, double nightPrice)
        {
            return 0.0;
        }
    }
}
