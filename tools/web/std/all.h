// Just enough of the C++ standard library for the engine to compile for a web page, where there isn't one.
// Sums come from JavaScript's Math. Nothing is ever given back: the engine asks for all its memory at the start.
#pragma once
using size_t = __SIZE_TYPE__; using int64_t = long long; using uint32_t = unsigned int;
extern "C" { float js_sin (float); float js_cos (float); float js_exp (float); double js_exp_d (double); float js_exp2 (float); float js_pow (float, float); float js_tanh (float); float js_atan2 (float, float); }
void* operator new (size_t); void* operator new[] (size_t); inline void* operator new (size_t, void* p) { return p; } void operator delete (void*) noexcept; void operator delete (void*, size_t) noexcept;
namespace std
{
using ::size_t; using ::int64_t; using ::uint32_t;
template <class T> struct remove_ref { using type = T; }; template <class T> struct remove_ref<T&> { using type = T; }; template <class T> struct remove_ref<T&&> { using type = T; };
template <class T> constexpr typename remove_ref<T>::type&& move (T&& t) { return static_cast<typename remove_ref<T>::type&&> (t); }
template <class E> class initializer_list { const E* b; size_t n; constexpr initializer_list (const E* p, size_t s) : b (p), n (s) {} public: constexpr initializer_list() : b (nullptr), n (0) {} constexpr const E* begin() const { return b; } constexpr const E* end() const { return b + n; } constexpr size_t size() const { return n; } };
template <class A, class B> struct pair { A first; B second; }; template <class A, class B> pair (A, B) -> pair<A, B>;
template <class T, size_t N> struct array
{
    T d[N];
    constexpr T& operator[] (size_t i) { return d[i]; } constexpr const T& operator[] (size_t i) const { return d[i]; }
    constexpr T* data() { return d; } constexpr const T* data() const { return d; } constexpr size_t size() const { return N; }
    constexpr T* begin() { return d; } constexpr T* end() { return d + N; } constexpr const T* begin() const { return d; } constexpr const T* end() const { return d + N; }
    void fill (const T& v) { for (auto& x : d) x = v; }
};
template <class T> class vector
{
    T* d = nullptr; size_t n = 0, room = 0;
    void need (size_t s) { if (s <= room) return; auto* p = (T*) operator new (s * sizeof (T)); for (size_t i = 0; i < n; ++i) new (p + i) T (std::move (d[i])); d = p; room = s; }
public:
    void assign (size_t s, const T& v) { need (s); n = s; for (size_t i = 0; i < s; ++i) d[i] = v; }
    void assign (const T* a, const T* b) { const auto s = (size_t) (b - a); need (s); n = s; for (size_t i = 0; i < s; ++i) d[i] = a[i]; }
    void push_back (T&& v) { if (n == room) need (n * 2 + 4); new (d + n++) T (std::move (v)); }
    T& operator[] (size_t i) { return d[i]; } const T& operator[] (size_t i) const { return d[i]; }
    T* begin() { return d; } T* end() { return d + n; } const T* begin() const { return d; } const T* end() const { return d + n; } T* data() { return d; } const T* data() const { return d; } size_t size() const { return n; } bool empty() const { return n == 0; }
};
enum memory_order { memory_order_relaxed, memory_order_acquire, memory_order_release, memory_order_acq_rel };   // one thread
template <class T> struct atomic
{
    T v {}; constexpr atomic() = default; constexpr atomic (T x) : v (x) {} atomic (const atomic&) = delete;
    T load (memory_order = memory_order_relaxed) const { return v; } void store (T x, memory_order = memory_order_relaxed) { v = x; } T operator= (T x) { return v = x; } operator T() const { return v; }
    T exchange (T x, memory_order = memory_order_relaxed) { T o = v; v = x; return o; } T fetch_add (T x, memory_order = memory_order_relaxed) { T o = v; v += x; return o; }
};
struct atomic_flag { bool v = false; bool test_and_set (memory_order) { bool o = v; v = true; return o; } void clear (memory_order) { v = false; } };
template <class T> struct unique_ptr { T* p = nullptr; T* release() { T* o = p; p = nullptr; return o; } };
template <class T> constexpr const T& min (const T& a, const T& b) { return b < a ? b : a; } template <class T> constexpr const T& max (const T& a, const T& b) { return a < b ? b : a; }
template <class T> constexpr T min (initializer_list<T> l) { T m = *l.begin(); for (auto& x : l) if (x < m) m = x; return m; }
template <class T> constexpr const T& clamp (const T& v, const T& a, const T& b) { return v < a ? a : b < v ? b : v; }
template <class I, class T> void fill (I a, I b, const T& v) { for (; a != b; ++a) *a = v; } template <class T, class N, class V> void fill_n (T* a, N n, V v) { for (N i = 0; i < n; ++i) a[i] = v; }
template <class T, class N> void copy_n (const T* a, N n, T* b) { for (N i = 0; i < n; ++i) b[i] = a[i]; }
inline float abs (float v) { return __builtin_fabsf (v); } inline double abs (double v) { return __builtin_fabs (v); } inline float sqrt (float v) { return __builtin_sqrtf (v); }
inline float floor (float v) { return __builtin_floorf (v); } inline double floor (double v) { return __builtin_floor (v); } inline long lround (double v) { return (long) __builtin_floor (v + 0.5); }
inline float copysign (float a, float b) { return __builtin_copysignf (a, b); } inline bool isfinite (float v) { return __builtin_fabsf (v) < __builtin_inff(); }
inline double fmod (double a, double b) { return a - b * __builtin_trunc (a / b); } inline float remainder (float a, float b) { return a - b * __builtin_rintf (a / b); }
inline float sin (float v) { return js_sin (v); } inline float cos (float v) { return js_cos (v); } inline float exp (float v) { return js_exp (v); } inline double exp (double v) { return js_exp_d (v); } inline float exp2 (float v) { return js_exp2 (v); }
inline float pow (float a, float b) { return js_pow (a, b); } inline float tanh (float v) { return js_tanh (v); } inline float atan2 (float a, float b) { return js_atan2 (a, b); }
}
#define ATOMIC_FLAG_INIT {}
