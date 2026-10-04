// C++ language features and the EDG runtime.
#include "out.h"
#include <new>
#include <typeinfo>
#include <initializer_list>

static int order[32];
static int norder;
static void note(int v) { order[norder++] = v; }

struct Tracker {
    int id;
    explicit Tracker(int i) : id(i) { note(id); }
    ~Tracker() { note(-id); }
};

static Tracker global1(1);              // constructed before main

struct Base {
    virtual ~Base() { note(100); }
    virtual int value() const { return 1; }
    int base_only() const { return 7; }
};
struct Left : virtual Base { int value() const override { return 2; } int l = 20; };
struct Right : virtual Base { int r = 30; };
struct Diamond : Left, Right { int value() const override { return 3; } };

struct Shape { virtual float area() const = 0; virtual ~Shape() = default; };
struct Rect : Shape {
    float w, h;
    Rect(float a, float b) : w(a), h(b) {}
    float area() const override { return w * h; }
};
struct Circle : Shape {
    float r;
    explicit Circle(float v) : r(v) {}
    float area() const override { return 3.0f * r * r; }
};

template <typename T, int N>
struct Stack {
    T items[N];
    int top = 0;
    void push(T v) { items[top++] = v; }
    T pop() { return items[--top]; }
    bool empty() const { return top == 0; }
};

template <typename T>
T sum(std::initializer_list<T> xs) { T s{}; for (T x : xs) s += x; return s; }

struct Vec2 {
    int x, y;
    Vec2 operator+(const Vec2 &o) const { return {x + o.x, y + o.y}; }
    bool operator==(const Vec2 &o) const { return x == o.x && y == o.y; }
};

struct Movable {
    int *p;
    explicit Movable(int v) : p(new int(v)) {}
    Movable(Movable &&o) noexcept : p(o.p) { o.p = nullptr; }
    ~Movable() { delete p; }
};

static int counter()
{
    static int calls = 0;
    static Tracker once(50);            // guarded local static
    return ++calls;
}

constexpr int cube(int x) { return x * x * x; }
static_assert(cube(3) == 27, "constexpr");

struct Counted {
    static int live;
    Counted() { live++; }
    ~Counted() { live--; }
};
int Counted::live = 0;

int main()
{
    out_i("global_ctor", order[0]);

    {
        Tracker a(2), b(3);
    }
    for (int i = 0; i < norder; i++)
        out_i("order", order[i]);

    Diamond d;
    Base *bp = &d;
    out_i("virtual", bp->value());
    out_i("vbase", bp->base_only());
    out_i("dyn_left", dynamic_cast<Left *>(bp) != nullptr);
    out_i("dyn_right_l", dynamic_cast<Right *>(bp)->r);
    out_i("cross", dynamic_cast<Right *>(static_cast<Left *>(&d))->r);
    Base plain;
    out_i("dyn_fail", dynamic_cast<Left *>(&plain) == nullptr);
    out_i("typeid_eq", typeid(*bp) == typeid(Diamond));
    out_i("typeid_ne", typeid(*bp) != typeid(Left));

    Shape *shapes[3] = { new Rect(2, 3), new Circle(1), new Rect(0.5f, 4) };
    float total = 0;
    for (Shape *s : shapes)
        total += s->area();
    out_f("areas", total);
    for (Shape *s : shapes)
        delete s;

    Stack<long long, 8> st;
    for (long long v = 1; v <= 5; v++)
        st.push(v << 33);
    long long acc = 0;
    while (!st.empty())
        acc += st.pop() >> 33;
    out_i("template", acc);

    out_i("init_list", sum({1, 2, 3, 4, 5}));
    out_f("init_list_f", sum({0.5f, 0.25f, 0.125f}));

    int k = 10;
    auto add_k = [k](int x) { return x + k; };
    auto bump = [&k]() { k++; };
    bump();
    out_i("lambda", add_k(5) + k);

    Vec2 v = Vec2{1, 2} + Vec2{3, 4};
    out_i("opplus", v.x * 10 + v.y);
    out_i("opeq", v == Vec2{4, 6});

    Movable m1(99);
    Movable m2(static_cast<Movable &&>(m1));
    out_i("moved_from", m1.p == nullptr);
    out_i("moved_to", *m2.p);

    out_i("counter1", counter());
    out_i("counter2", counter());

    Counted *arr = new Counted[5];
    out_i("live_new", Counted::live);
    delete[] arr;
    out_i("live_delete", Counted::live);

    alignas(Counted) static char raw[1];
    Counted *pc = new (raw) Counted;
    out_i("placement", Counted::live);
    pc->~Counted();

    out_i("constexpr", cube(4));
    return 0;
}
