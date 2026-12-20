#include <algorithm>      // std::fill, std::copy, std::equal, std::lexicographical_compare_three_way
#include <cassert>        // assert, catching bugs in debug builds
#include <compare>        // three-way comparison
#include <cstddef>        // std::size_t
#include <concepts>       // std::regular, std::three_way_comparable
#include <initializer_list>
#include <iterator>       // std::distance
#include <memory>         // std::unique_ptr
#include <stdexcept>      // std::out_of_range
#include <utility>        // std::swap, std::exchange

#pragma warning(push)
#pragma warning(disable : 26446) // bounds.4 - subscript operator use

template<typename T>
class Vec{
	static_assert(std::regular<T>, "Vec<T> requires T to be regular");

public:
	using value_type = T;
	using iterator = T*;
	using const_iterator = const T*;
	using size_type = std::size_t;
	using reference = T&;
	using const_reference = const T&;
	using pointer = T*;
	using const_pointer = const T*;

	Vec() noexcept = default; 
	~Vec() noexcept = default; //default destructor is ideal, unique_ptr will clean up.
	
	// count constructor, allocates 'count' default-constructed T's.
	// this is the only constructor that allocates memory.
	// all other ctors delegate to this one.
	explicit Vec(size_type count)
		: _data(count ? std::make_unique<value_type[]>(count) : nullptr)
		, _size(count){}

	// fill constructor: constructs 'count' copies of 'val'
	Vec(size_type count, const value_type& val)
		: Vec(count) // delegate to count ctor for the allocation
	{
		std::fill(begin(), end(), val);
	}

	// range constructor, accepting a pair of forward iterators
	// notice that we are constraining the template parameter using a concept!
	template<std::forward_iterator It>
	Vec(It first, It last)
		: Vec(std::ranges::distance(first, last)){
		[[gsl::suppress("stl.1", "copy destination is sized correctly by the delegating constructor")]]
		std::copy(first, last, begin());
	}

	Vec(std::initializer_list<value_type> l)
		: Vec(l.begin(), l.end()) // delegate to the range ctor
	{}

	// copy ctor
	Vec(const Vec& that)
		: Vec(that.begin(), that.end()) // delegate to range ctor
	{}

	// move ctor
	Vec(Vec&& that) noexcept
		: _data(std::exchange(that._data, nullptr))
		, _size(std::exchange(that._size, 0)){}

	// Moving into a temporary empties the source. Swapping then gives us
	// its array, and the temporary releases our previous array.
	Vec& operator=(Vec&& that) noexcept{
		Vec temp(std::move(that));
		swap(temp);
		return *this;
	}

	// Copy before replacing the old array to provide the strong guarantee.
	Vec& operator=(const Vec& that){
		auto temp(that);
		swap(temp);
		return *this;
	}

	// Equality makes Vec a regular type. A generic element comparison may throw.
	bool operator==(const Vec& that) const {
		if(size() != that.size()) return false;
		return std::ranges::equal(*this, that);
	}
		
	//three-way comparison operator, to generate all the other comparison operators for us!
	// ... but does require that T is itself three-way comparable. Might be too much to ask.
	auto operator<=>(const Vec& that) const requires std::three_way_comparable<T> {
		return std::lexicographical_compare_three_way(
			begin(), end(),
			that.begin(), that.end()		
		);
	}

	//the expected container interface, as per cppreference on std::vector:	
	auto data() noexcept		-> pointer			{ return _data.get(); }
	auto data() const noexcept	-> const_pointer	{ return _data.get(); }

	auto begin() noexcept		-> iterator			{ return data(); };
	auto begin() const noexcept -> const_iterator	{ return data(); };
	
	auto end() noexcept			-> iterator			{ return empty() ? begin() : std::next(begin(), size()); }
	auto end() const noexcept	-> const_iterator	{ return empty() ? begin() : std::next(begin(), size()); }
	
	auto size() const noexcept	-> size_type		{ return _size; }	
	auto empty() const noexcept -> bool				{ return size() == 0; }
	
	auto clear() noexcept		-> void				{ *this = {}; } 
	// noexcept is correct here.
	// clear() assigns a default-constructed Vec to itself. This cannot throw:
	// our default ctor is noexcept, and the parameter to operator=
	// is move-constructed with no allocations.
		
	auto operator[](size_type index) noexcept -> reference {
		assert(index < size() && "Vec<T>: Index out of bounds in operator[]");
		return _data[index];
	}	
	auto operator[](size_type index) const noexcept -> const_reference{
		assert(index < size() && "Vec<T>: Index out of bounds in operator[]");
		return _data[index];
	}

	auto front() noexcept -> reference{
		assert(!empty() && "Calling front() on an empty vec is undefined behavior!");
		return (*this)[0]; //use operator[] for all index accesses.
	}
	auto front() const noexcept -> const_reference{
		assert(!empty() && "Calling front() on an empty vec is undefined behavior!");
		return (*this)[0];
	}

	auto back() noexcept -> reference{
		assert(!empty() && "Calling back() on an empty vec is undefined behavior!");
		return (*this)[size() - 1];
	}
	auto back() const noexcept -> const_reference{
		assert(!empty() && "Calling back() on an empty vec is undefined behavior!");
		return (*this)[size() - 1];
	}	

	auto at(size_type index) -> reference{
		if(index < size()){
			return (*this)[index];
		}
		throw std::out_of_range("Vec<T>: Index out of bounds in at()");
	}
	auto at(size_type index) const -> const_reference{
		if(index < size()){
			return (*this)[index];
		}
		throw std::out_of_range("Vec<T>: Index out of bounds in at()");
	}

	auto swap(Vec& that) noexcept -> void{
		using std::swap; //std::swap two-step, to let us use ADL.
		swap(_data, that._data);
		swap(_size, that._size);
	}
	//two-argument swap function as friend
	friend auto swap(Vec& a, Vec& b) noexcept -> void{
		a.swap(b); //delegate to the member version
	}

private:	
	std::unique_ptr<value_type[]> _data = nullptr;
	size_type _size = 0;
};


#pragma warning(pop)

int main(){
	//check that Vec<T> is a regular type, using the std::regular concept
	static_assert(std::regular<Vec<int>>, "Vec<T> should be regular");

  // 1) Default construction
	{
		Vec<int> v;
		assert(v.empty());
		assert(v.size() == 0);
		assert(v.data() == nullptr);

		// range-for over empty
		for([[maybe_unused]] const int x : v){			
			assert(false && "Range-for over empty Vec should not execute body");
		}
	}

	// 2) Initializer-list construction, range-for, front/back
	{
		Vec<int> v{1, 2, 3, 4};
		assert(!v.empty());
		assert(v.size() == 4);
		assert(v.front() == 1);
		assert(v.back() == 4);

		int sum = 0;
		for(const int x : v){
			sum += x;
		}
		assert(sum == 1 + 2 + 3 + 4);
	}

	// 3) (count, value) constructor + std::all_of
	{
		Vec<int> v(5, 42);
		assert(v.size() == 5);
		const bool all_42 = std::all_of(v.begin(), v.end(),
			[](int x){ return x == 42; });
		assert(all_42);
	}

	// 4) Copy constructor
	{
		Vec<int> a{1, 2, 3};
		Vec<int> b = a;  // copy-ctor
		assert(b == a);
		assert(b.size() == a.size());
		// make sure it's a deep copy (different buffers)
		assert(b.data() != a.data());
	}

	// 5) Copy assignment
	{
		Vec<int> a{5, 6, 7};
		Vec<int> b;
		b = a;  // copy-assign
		assert(b == a);
		assert(b.size() == a.size());
		assert(b.data() != a.data());
	}

	// 6) Move constructor
	{
		Vec<int> src{10, 11, 12};
		auto* old_data = src.data();
		Vec<int> dst = std::move(src);
		assert(dst.size() == 3);
		assert(dst.front() == 10);
		assert(dst.back() == 12);
		assert(dst.data() == old_data);
		assert(src.empty());
		assert(src.data() == nullptr);
	}

	// 7) Move assignment
	{
		Vec<int> src{20, 21};
		Vec<int> dst{1, 2, 3, 4};
		auto* src_data = src.data();
		dst = std::move(src);
		assert(dst.size() == 2);
		assert(dst.front() == 20);
		assert(dst.back() == 21);
		assert(dst.data() == src_data);
		assert(src.empty());
		assert(src.data() == nullptr);

		src = Vec<int>(3, 42);
		assert(src.size() == 3 && src.front() == 42);

		Vec<int>& same = dst;
		dst = std::move(same);
		assert(dst.size() == 2 && dst.front() == 20);
	}

	// 8) Comparison operators (== and <)
	{
		Vec<int> a{1, 2, 3};
		Vec<int> b{1, 2, 3};
		Vec<int> c{1, 2, 4};
		Vec<int> d{1, 2};

		assert(a == b);
		assert(!(a == c));
		assert(a < c);   // 3 < 4
		assert(d < a);   // prefix is smaller (2 elements vs 3)
		assert(!(c < a));
	}

	// 9) at() with valid and invalid index
	{
		Vec<int> v{10, 20, 30};
		assert(v.at(0) == 10);
		assert(v.at(1) == 20);
		assert(v.at(2) == 30);

		bool threw = false;
		try{
			v.at(3); // out of range
		} catch(const std::out_of_range&){
			threw = true;
		}
		assert(threw && "v.at(3) should throw std::out_of_range");
	}

	// 10) clear(), std::sort, and swap()
	{
		Vec<int> v{3, 1, 4, 1, 5};
		std::sort(v.begin(), v.end());
		Vec<int> sorted{1, 1, 3, 4, 5};
		assert(v.size() == 5);
		assert(v == sorted);

		// friend swap + member swap
		Vec<int> a{1, 2};
		Vec<int> b{9, 8, 7};
		swap(a, b); // ADL to friend

		assert(a.size() == 3);
		assert(b.size() == 2);
		assert(a.front() == 9 && a.at(1) == 8 && a.back() == 7);
		assert(b.front() == 1 && b.back() == 2);

		v.clear();
		assert(v.empty());
		assert(v.size() == 0);		
		assert(v.data() == nullptr);
	}

	return 0;
}
