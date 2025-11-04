#pragma once
#include <type_traits>
template< typename T, typename V >
struct Pair
{
	static_assert(std::is_default_constructible< T >::value, "T must be default constructible");
	static_assert(std::is_default_constructible< V >::value, "V must be default constructible");
	T m_first;
	V m_second;
};
