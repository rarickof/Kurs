namespace KursVar_2
{
    // Интерфейс объекта поведения: правило отмены бронирования.
    // Бронирование (Booking) не решает само, сколько стоит отмена, а поручает расчёт
    // объекту, реализующему этот интерфейс. Подставка другого объекта - изменение поведения
    public interface ICancellationPolicy
    {
        // Штраф в рублях за отмену брони.
        // hoursBeforeArrival - за сколько часов до заезда отменяют, nightPrice - цена одной ночи
        double PenaltyFor(int hoursBeforeArrival, double nightPrice);
    }
}
