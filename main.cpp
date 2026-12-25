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
