using System;

namespace KursVar_2
{
    // ЛР6 обобщённый класс - каталог номеров гостиницы (аналог шаблона RoomCatalog из C++).

    // Параметр типа T - вид номеров в каталоге:
    // RoomCatalog<EconomyRoom>, RoomCatalog<LuxuryRoom> или общий RoomCatalog<BaseRoom>.

    // Ограничение «where T : BaseRoom» - аналог концепта std::derived_from: T - BaseRoom или его наследник.
    // Благодаря ему внутри класса можно вызывать методы BaseRoom (IsAvailable)

    // Обобщения C# и шаблоны C++ - не одно и то же:
    //   - тело класса проверяется один раз по ограничению (шаблон C++ проверяется на каждом типе);
    //   - для ссылочных типов (все наши номера - классы) JIT создаёт ОДИН общий код для всех
    //     вариантов RoomCatalog<...>, для значимых - свой на каждый тип; код создаётся во время работы;
    //   - тип известен и во время работы: RoomCatalog<EconomyRoom> и RoomCatalog<LuxuryRoom> -
    //     разные типы (в Java они стираются до одного).
    public class RoomCatalog<T> where T : BaseRoom
    {
        private readonly string _name;    // Название каталога
        private T[] _items;               // Каталог хранит ссылки на номера
        private int _count;               // Сколько номеров сейчас в массиве
        private int _capacity;            // На сколько элементов выделена память
        private const int INITIAL_CAPACITY = 4;

        // Создаёт пустой каталог с названием.
        // Бросает ArgumentException, если название пустое
        public RoomCatalog(string name)
        {
            if (String.IsNullOrEmpty(name))
            {
                throw new ArgumentException("название каталога не может быть пустым");
            }

            _name = name;
            _items = new T[INITIAL_CAPACITY];
            _count = 0;
            _capacity = INITIAL_CAPACITY;
        }

        // Увеличение ёмкости в 2 раза: ссылки на номера перекладываются в новый массив
        private void ResizeArray()
        {
            int newCapacity = _capacity * 2;
            T[] newArray = new T[newCapacity];

            for (int i = 0; i < _count; i++)
            {
                newArray[i] = _items[i];
            }

            _items = newArray;
            _capacity = newCapacity;
        }

        // Проверка индекса для индексатора и ReleaseAt.
        // Бросает ArgumentOutOfRangeException при неверном индексе
        private void CheckIndex(int index)
        {
            if (index < 0 || index >= _count)
            {
                throw new ArgumentOutOfRangeException(nameof(index), index, "индекс каталога вне диапазона");
            }
        }

        /*===== Обычные (необобщённые) методы =====*/
        // Всё, что им нужно, задано параметром класса T.

        // Добавляет номер в каталог; при нехватке места расширяет массив.
        // Бросает ArgumentNullException, если номер не задан
        public void Add(T item)
        {
            if (item is null)
            {
                throw new ArgumentNullException(nameof(item), "нельзя добавить в каталог пустой номер");
            }
            if (_count >= _capacity)
            {
                ResizeArray();
            }
            _items[_count] = item;
            ++_count;
        }

        // Номер по позиции: индексатор вместо operator[] из C++. Возвращает ТОЧНЫЙ тип T, а не
        // BaseRoom: все методы наследника доступны без приведения типа - выигрыш статической типизации
        // перед хранением всего через базовый класс. Бросает ArgumentOutOfRangeException при неверном индексе
        public T this[int index]
        {
            get
            {
                CheckIndex(index);
                return _items[index];
            }
        }

        // Сколько номеров свободно (IsAvailable доступен благодаря ограничению where T : BaseRoom)
        public int CountAvailable()
        {
            int count = 0;
            for (int i = 0; i < _count; i++)
            {
                if (_items[i].IsAvailable())
                {
                    ++count;
                }
            }
            return count;
        }

        // Изъять номер из каталога: остальные сдвигаются влево, номер возвращается вызывающему коду.
        // Бросает ArgumentOutOfRangeException при неверном индексе
        public T ReleaseAt(int index)
        {
            CheckIndex(index);
            T item = _items[index];
            for (int i = index; i < _count - 1; i++)
            {
                _items[i] = _items[i + 1];
            }
            --_count;
            _items[_count] = default!;   // сбросить ссылку: каталог больше не держит номер
            return item;
        }

        /*===== Обобщённый метод: свой параметр U помимо параметра класса T =====*/

        // Забирает все номера из другого каталога, оставляя его пустым.
        // U - вид номеров в другом каталоге. Ограничение «where U : T»: U обязан быть наследником T
        // (аналог requires std::derived_from<U, T>). Поэтому общий каталог RoomCatalog<BaseRoom>
        // может забрать каталог эконома (U = EconomyRoom: эконом - тоже BaseRoom), а наоборот нельзя:
        //   all.TakeAll(economy);    // можно
        //   economy.TakeAll(all);    // ошибка CS0311: в общем каталоге могут быть и Люксы
        public void TakeAll<U>(RoomCatalog<U> other) where U : T
        {
            // Каталог в самого себя (U == T): без проверки номера бесконечно изымались бы
            // и возвращались обратно, а цикл ниже никогда бы не закончился
            if (ReferenceEquals(this, other))
            {
                return;
            }

            while (other.Count > 0)
            {
                Add(other.ReleaseAt(0));   // U -> T: U наследник T, приведение типа не нужно
            }
        }

        // Сколько номеров в каталоге (свойство вместо метода Size() из C++)
        public int Count
        {
            get { return _count; }
        }

        // Название каталога
        public string Name
        {
            get { return _name; }
        }
    }
}
