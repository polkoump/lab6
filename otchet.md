## Московский государственный технический университет имени Н.Э. Баумана

# Отчёт по лабораторной работе «Изучение “умных” указателей»


**Выполнила:** Смирнова Полина Игоревна  
**Проверил:** Барыкин Дмиртий Ваильевич  
**Группа:** ИУ8-14  
**Вариант:** 22

**Москва, 2026**

## 1. Цель работы

Разобраться, как работают «умные» указатели, и написать свои упрощённые аналоги `std::unique_ptr` и `std::shared_ptr`. Освоить конструкторы копирования и перемещения и шаблоны с переменным числом параметров.

## 2. Задание

**Часть 1.** Написать шаблон `MyUnique`: конструктор из «сырого» указателя, деструктор, конструкторы копирования и перемещения, присваивание копированием и перемещением, метод `get`, операции `*` и `->`. Копирование запретить. Написать функцию `Make_MyUnique` с переменным числом параметров.

**Часть 2.** Написать шаблон `MyShared`, который разрешает копирование, и функцию `Make_MyShared`.

В `main` показать все возможности обоих шаблонов на объектах своего класса. Взят банковский кредит `BankCredit` (фамилия, сумма, ставка, срок).

## 3. Краткая теория

«Умный» указатель — это объект, внутри которого лежит обычный указатель. Когда такой объект исчезает, деструктор освобождает память, поэтому писать `delete` вручную не нужно.

- **Единоличное владение** (`MyUnique`): у объекта один хозяин. Копировать нельзя, можно только передать другому.
- **Совместное владение** (`MyShared`): хозяев может быть несколько. У них общий счётчик. Объект удаляется, когда счётчик становится равен нулю.
- **Перемещение** забирает указатель у источника и оставляет его пустым. `std::move` сам ничего не переносит, а только разрешает это сделать.
- **Variadic template** принимает любое число параметров. `std::forward` передаёт их в конструктор, не меняя вид ссылки.

## 4. Устройство шаблонов

| Действие | MyUnique | MyShared |
| --- | --- | --- |
| Конструктор копирования | запрещён (`= delete`) | тот же объект, счётчик +1 |
| Присваивание копированием | запрещено (`= delete`) | старый объект отпускается, счётчик нового +1 |
| Конструктор перемещения | забирает указатель | забирает указатель и счётчик |
| Присваивание перемещением | удаляет старый объект, забирает новый | отпускает старый объект, забирает новый |
| Деструктор | всегда удаляет объект | удаляет, если это последний владелец |

## 5. Текст программы

```cpp
#include <iostream>
#include <string>
#include <iomanip>
#include <utility>
#include <cstddef>
#include <type_traits>

using namespace std;

class BankCredit
{
    string name;
    double amount;
    double rate;
    int months;

public:
    BankCredit(const string& name, double amount, double rate, int months)
        : name(name), amount(amount), rate(rate), months(months)
    {
        cout << "  [sozdan kredit: " << this->name << "]" << endl;
    }

    ~BankCredit()
    {
        cout << "  [udalen kredit: " << name << "]" << endl;
    }

    void setAmount(double value) { amount = value; }

    void print() const
    {
        cout << fixed << setprecision(2)
             << name << ", summa " << amount << " rub., stavka " << rate
             << "%, srok " << months << " mes." << endl;
    }
};

template<class T>
class MyUnique
{
    T* p = nullptr;

public:
    explicit MyUnique(T* p = nullptr) : p(p) {}

    ~MyUnique() { delete p; }

    MyUnique(const MyUnique&) = delete;
    MyUnique& operator=(const MyUnique&) = delete;

    MyUnique(MyUnique&& other) noexcept : p(other.p)
    {
        other.p = nullptr;
    }

    MyUnique& operator=(MyUnique&& other) noexcept
    {
        if (this != &other)
        {
            delete p;
            p = other.p;
            other.p = nullptr;
        }
        return *this;
    }

    T* get() const { return p; }
    T& operator*() const { return *p; }
    T* operator->() const { return p; }
};

template<class T, class... Args>
MyUnique<T> Make_MyUnique(Args&&... args)
{
    return MyUnique<T>(new T(forward<Args>(args)...));
}

template<class T>
class MyShared
{
    T* p = nullptr;
    size_t* count = nullptr;

    void release()
    {
        if (count && --(*count) == 0)
        {
            delete p;
            delete count;
        }
        p = nullptr;
        count = nullptr;
    }

public:
    explicit MyShared(T* p = nullptr)
        : p(p), count(p ? new size_t(1) : nullptr) {}

    ~MyShared() { release(); }

    MyShared(const MyShared& other) : p(other.p), count(other.count)
    {
        if (count) ++(*count);
    }

    MyShared(MyShared&& other) noexcept : p(other.p), count(other.count)
    {
        other.p = nullptr;
        other.count = nullptr;
    }

    MyShared& operator=(const MyShared& other)
    {
        if (this != &other)
        {
            release();
            p = other.p;
            count = other.count;
            if (count) ++(*count);
        }
        return *this;
    }

    MyShared& operator=(MyShared&& other) noexcept
    {
        if (this != &other)
        {
            release();
            p = other.p;
            count = other.count;
            other.p = nullptr;
            other.count = nullptr;
        }
        return *this;
    }

    T* get() const { return p; }
    T& operator*() const { return *p; }
    T* operator->() const { return p; }

    size_t use_count() const { return count ? *count : 0; }
};

template<class T, class... Args>
MyShared<T> Make_MyShared(Args&&... args)
{
    return MyShared<T>(new T(forward<Args>(args)...));
}

static_assert(!is_copy_constructible<MyUnique<int>>::value, "MyUnique nelzya kopirovat");
static_assert(!is_copy_assignable<MyUnique<int>>::value, "MyUnique nelzya prisvaivat kopiey");
static_assert(is_copy_constructible<MyShared<int>>::value, "MyShared mozhno kopirovat");

template<class Ptr>
void show(const string& title, const Ptr& ptr)
{
    cout << title << ": ";
    if (ptr.get())
        ptr->print();
    else
        cout << "pusto" << endl;
}

void demoUnique()
{
    cout << "===== Chast 1. MyUnique =====" << endl;

    cout << "\n1) Konstruktor iz syrogo ukazatelya" << endl;
    MyUnique<BankCredit> a(new BankCredit("Ivanov", 500000, 14.5, 36));
    show("a", a);

    cout << "\n2) Make_MyUnique" << endl;
    auto b = Make_MyUnique<BankCredit>("Petrov", 1200000, 12.0, 60);
    show("b", b);

    cout << "\n3) Operacii ->, * i metod get" << endl;
    b->setAmount(1100000);
    (*b).print();
    BankCredit* raw = b.get();
    raw->print();

    cout << "\n4) Konstruktor peremeshcheniya: c zabiraet obekt u a" << endl;
    MyUnique<BankCredit> c(move(a));
    show("a", a);
    show("c", c);

    cout << "\n5) Prisvaivanie peremeshcheniem: c = move(b)" << endl;
    c = move(b);
    show("b", b);
    show("c", c);

    cout << "\n6) Avtomaticheskoe udalenie v konce bloka" << endl;
    {
        auto temp = Make_MyUnique<BankCredit>("Sidorov", 300000, 17.0, 24);
        show("temp", temp);
    }
    cout << "Blok zakonchilsya" << endl;

    cout << "\nKonec demonstracii chasti 1" << endl;
}

void demoShared()
{
    cout << "\n===== Chast 2. MyShared =====" << endl;

    cout << "\n1) Konstruktor iz syrogo ukazatelya" << endl;
    MyShared<BankCredit> a(new BankCredit("Smirnov", 800000, 13.0, 48));
    show("a", a);
    cout << "vladelcev: " << a.use_count() << endl;

    cout << "\n2) Make_MyShared" << endl;
    auto b = Make_MyShared<BankCredit>("Kuznecov", 250000, 18.5, 12);
    show("b", b);

    cout << "\n3) Konstruktor kopirovaniya: c(a)" << endl;
    MyShared<BankCredit> c(a);
    cout << "vladelcev u a: " << a.use_count() << endl;

    cout << "\n4) Izmenenie cherez c vidno cherez a" << endl;
    c->setAmount(750000);
    (*a).print();
    cout << "adresa sovpadayut: " << boolalpha << (a.get() == c.get()) << endl;

    cout << "\n5) Konstruktor peremeshcheniya: d(move(c))" << endl;
    MyShared<BankCredit> d(move(c));
    show("c", c);
    cout << "vladelcev u d: " << d.use_count() << endl;

    cout << "\n6) Prisvaivanie kopirovaniem: b = a" << endl;
    b = a;
    cout << "vladelcev u b: " << b.use_count() << endl;

    cout << "\n7) Prisvaivanie peremeshcheniem: c = move(d)" << endl;
    c = move(d);
    show("d", d);
    show("c", c);
    cout << "vladelcev u c: " << c.use_count() << endl;

    cout << "\n8) Kopiya vnutri bloka" << endl;
    {
        MyShared<BankCredit> temp = a;
        cout << "v bloke vladelcev: " << a.use_count() << endl;
    }
    cout << "posle bloka vladelcev: " << a.use_count() << endl;

    cout << "\nKonec demonstracii chasti 2" << endl;
}

int main()
{
    demoUnique();
    demoShared();
    return 0;
}
```

## 6. Результаты работы

```text
===== Chast 1. MyUnique =====

1) Konstruktor iz syrogo ukazatelya
  [sozdan kredit: Ivanov]
a: Ivanov, summa 500000.00 rub., stavka 14.50%, srok 36 mes.

2) Make_MyUnique
  [sozdan kredit: Petrov]
b: Petrov, summa 1200000.00 rub., stavka 12.00%, srok 60 mes.

3) Operacii ->, * i metod get
Petrov, summa 1100000.00 rub., stavka 12.00%, srok 60 mes.
Petrov, summa 1100000.00 rub., stavka 12.00%, srok 60 mes.

4) Konstruktor peremeshcheniya: c zabiraet obekt u a
a: pusto
c: Ivanov, summa 500000.00 rub., stavka 14.50%, srok 36 mes.

5) Prisvaivanie peremeshcheniem: c = move(b)
  [udalen kredit: Ivanov]
b: pusto
c: Petrov, summa 1100000.00 rub., stavka 12.00%, srok 60 mes.

6) Avtomaticheskoe udalenie v konce bloka
  [sozdan kredit: Sidorov]
temp: Sidorov, summa 300000.00 rub., stavka 17.00%, srok 24 mes.
  [udalen kredit: Sidorov]
Blok zakonchilsya

Konec demonstracii chasti 1
  [udalen kredit: Petrov]

===== Chast 2. MyShared =====

1) Konstruktor iz syrogo ukazatelya
  [sozdan kredit: Smirnov]
a: Smirnov, summa 800000.00 rub., stavka 13.00%, srok 48 mes.
vladelcev: 1

2) Make_MyShared
  [sozdan kredit: Kuznecov]
b: Kuznecov, summa 250000.00 rub., stavka 18.50%, srok 12 mes.

3) Konstruktor kopirovaniya: c(a)
vladelcev u a: 2

4) Izmenenie cherez c vidno cherez a
Smirnov, summa 750000.00 rub., stavka 13.00%, srok 48 mes.
adresa sovpadayut: true

5) Konstruktor peremeshcheniya: d(move(c))
c: pusto
vladelcev u d: 2

6) Prisvaivanie kopirovaniem: b = a
  [udalen kredit: Kuznecov]
vladelcev u b: 3

7) Prisvaivanie peremeshcheniem: c = move(d)
d: pusto
c: Smirnov, summa 750000.00 rub., stavka 13.00%, srok 48 mes.
vladelcev u c: 3

8) Kopiya vnutri bloka
v bloke vladelcev: 4
posle bloka vladelcev: 3

Konec demonstracii chasti 2
  [udalen kredit: Smirnov]
```

Программа собрана компилятором g++ (стандарт C++17) без предупреждений. Проверка AddressSanitizer не нашла утечек и ошибок памяти. Если добавить в программу строку `MyUnique<BankCredit> d(c);`, компилятор выдаёт ошибку об удалённом конструкторе.

## 7. Выводы

Написаны два шаблона «умных» указателей и функции для создания объектов. `MyUnique` гарантирует одного владельца и передаёт объект только перемещением. `MyShared` позволяет нескольким указателям делить один объект и удаляет его вместе с последним из них. Все объекты удаляются автоматически, без `delete` в `main`.

Это учебные упрощения. В отличие от стандартных указателей, здесь нельзя задать свою функцию удаления, нет поддержки массивов и `weak_ptr`, а счётчик не рассчитан на работу из нескольких потоков.

## 8. Контрольные вопросы для защиты

**Почему у MyUnique запрещено копирование?** Два указателя удалили бы один и тот же объект дважды.

**Почему счётчик MyShared лежит в куче?** Он должен быть один на всех владельцев, а не свой в каждой копии.

**Зачем нужна проверка `this != &other`?** Без неё присваивание самому себе могло бы удалить объект и оставить висячий указатель.

**Что нужно помнить об указателе, полученном через `get`?** Он не владеет объектом. После удаления объекта пользоваться им нельзя.
