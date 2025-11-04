#pragma once
#include <type_traits>

#include <cstdint>
template< typename T >
struct Node
{
	static_assert(std::is_default_constructible< T >::value, "T must be default constructible");
	T m_value;
	Node* m_previous;
	Node* m_next;
	Node() : m_previous(nullptr), m_next(nullptr) {}
};

template< typename T >
class Stack
{
  public:
	using size_type = std::size_t;

  private:
	Node< T >* m_top;
	size_type m_size;

  public:
	Stack();
	Stack(Stack&& other) noexcept;
	Stack& operator=(Stack&& other) noexcept;
	T pop() noexcept;
	void erase(Node< T >* node) noexcept;
	Node< T >* push(T value);
	bool empty() noexcept;
	size_type getSize() noexcept { return m_size; }
	void clear() noexcept;
	~Stack();
};
template< typename T >
Stack< T >& Stack< T >::operator=(Stack&& other) noexcept
{
	if (this == &other)
	{
		return *this;
	}
	clear();
	m_top = other.m_top;
	m_size = other.m_size;
	other.m_top = nullptr;
	other.m_size = 0;
	return *this;
}
template< typename T >
Stack< T >::Stack(Stack&& other) noexcept
{
	m_top = other.m_top;
	m_size = other.m_size;
	other.m_top = nullptr;
	other.m_size = 0;
}
template< typename T >
void Stack< T >::clear() noexcept
{
	while (m_size > 0)
	{
		pop();
	}
}
template< typename T >
Stack< T >::Stack()
{
	m_top = new Node< T >;
	m_size = 0;
}
template< typename T >
bool Stack< T >::empty() noexcept
{
	return m_size == 0;
}

template< typename T >
T Stack< T >::pop() noexcept
{
	T result = m_top->m_value;
	Node< T >* before = m_top;
	m_top = m_top->m_previous;
	m_top->m_next = nullptr;
	delete before;
	m_size--;
	return result;
}
template< typename T >
Node< T >* Stack< T >::push(T value)
{
	auto* newTop = new Node< T >;
	m_top->m_next = newTop;
	newTop->m_previous = m_top;
	m_top = newTop;
	m_top->m_value = value;
	m_size++;
	return m_top;
}

template< typename T >
void Stack< T >::erase(Node< T >* node) noexcept
{
	if (node->m_previous != nullptr)
	{
		node->m_previous->m_next = node->m_next;
	}
	if (node != m_top)
	{
		node->m_next->m_previous = node->m_previous;
	}
	else
	{
		m_top = node->m_previous;
	}
	delete node;
	m_size--;
}

template< typename T >
Stack< T >::~Stack()
{
	clear();
	delete m_top;
}
