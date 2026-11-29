Где что реализовано (C++)
Задание	Где
1. Интерфейс	IServiceBundle.hpp, ICancellationPolicy.hpp — только чисто виртуальные методы и виртуальный деструктор, полей нет
2. Работа через интерфейс	chargeForService(const IServiceBundle&, …) в ServiceCharge.cpp; в main.cpp — reportServiceCharge
3. Множественное наследование	StandardRoom, LuxuryRoom : BaseRoom + IServiceBundle
4. Раннее / позднее связывание	невиртуальный getKind() против виртуального getDescription(), showBinding в main.cpp
5. dynamic_cast	Hotel::orderService, demoDynamicCast в main.cpp
6. Конфигурирование	BaseRoom::m_cancellationPolicy (unique_ptr<ICancellationPolicy>), CancellationPolicies.*, setCancellationPolicy
7. Исключения	HotelExceptions.hpp; throw в BaseRoom, Guest, Hotel, LuxuryRoom; catch в main.cpp
noexcept	деструкторы и перемещающие операции всех классов; проверка static_assert в начале main.cpp

Описание проекта:
Класс Hotel владеет массивом объектов Room. Номера не могут существовать без отеля. При уничтожении отеля номера уничтожаются автоматически.
Агрегация (Использование):
Класс Room хранит указатель на заселенного гостя (Guest*). Номер использует гостя, но не управляет его временем жизни (при выселении или уничтожении номера гость продолжает существовать).
Деструктор (~Class)
Конструктор копирования

Инкапсуляция и Инварианты:
Все поля скрыты (private). Объекты самостоятельно следят за корректностью своего состояния. Реализованы запрет на заселение в занятый номер, запрет на создание номера с ценой <= 0).

Демонстрация времени жизни:
В main.cpp организован вложенный блок { ... }, показывающий разницу в вызове деструкторов для композиционных и агрегационных связей.

При использовании VS 2026:
Открыть решение (.sln) или папку с проектом в Visual Studio.
Убедится, что кодировка консоли поддерживает кириллицу (в коде уже вызывается std::setlocale(LC_ALL, "Russian");).
Запустить проект без отладки (Ctrl + F5), чтобы консольное окно не закрылось сразу после завершения программы и вы успели увидеть порядок вызова деструкторов.

Сборка и запуск при использовании компилятора g++ с поддержкой C++17:
`bash
cd cpp-version/lab2
g++ -std=c++17 -Iinclude src/Module.cpp src/Crew.cpp src/Station.cpp src/main.cpp -o lab2
./lab2
