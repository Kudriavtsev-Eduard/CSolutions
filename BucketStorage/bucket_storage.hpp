#pragma once

#include "pair.hpp"
#include "stack.hpp"

#include <cmath>
#include <cstdint>
#include <iterator>
#include <limits>
#include <new>
#include <stdexcept>

template< typename T >
class BucketStorage
{
  public:
	using size_type = std::size_t;
	using value_type = T;
	using pointer = T *;
	using reference = T &;
	using difference_type = std::ptrdiff_t;
	using const_reference = const T &;

  private:
	class Block
	{
		friend BucketStorage;

	  private:
		std::uint64_t m_number;
		size_type m_capacity;
		size_type m_size;
		size_type m_first;
		size_type m_last;
		pointer m_data;
		std::uint64_t *m_keys;
		Pair< size_type, size_type > *m_prev_next;
		Stack< size_type > m_deleted;
		Block *m_previous_block;
		Block *m_next_block;
		Node< Block * > *m_position;

	  public:
		explicit Block(size_type capacity = 64, std::uint64_t input_number = 0);
		~Block();

		size_type insert(value_type &&value);
		size_type insert(const value_type &value);
		size_type erase(size_type index);

		bool empty() noexcept { return m_size == 0; }
		bool full() noexcept { return m_size == m_capacity; }
		size_type forward(size_type current) noexcept { return m_prev_next[current].m_second; }
		size_type backward(size_type current) noexcept { return m_prev_next[current].m_first; }
		void setPosition(Node< Block * > *newPosition) noexcept { m_position = newPosition; }
		void resetPosition() noexcept { m_position = nullptr; }
	};
	void linkBlocks(Block *block1, Block *block2);
	Block *m_first_block;
	Block *m_last_block;
	Stack< Block * > m_free_blocks;
	size_type m_block_capacity;
	size_type m_size;
	size_type m_block_count;

	void eraseBlock(Block *block) noexcept;
	Block *addBlock();
	Block *getFreeBlock() noexcept;
	void insertFreeBlock(Block *block) { block->setPosition(m_free_blocks.push(block)); }
	struct basic_iterator
	{
		friend BucketStorage;
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = BucketStorage::value_type;
		using reference = BucketStorage::reference;
		using pointer = BucketStorage::pointer;
		using difference_type = BucketStorage::difference_type;
		using const_reference = BucketStorage::const_reference;
		basic_iterator(Block *block, size_type index) noexcept : m_block(block), m_index(index) {}
		basic_iterator &operator++();
		basic_iterator operator++(int);
		basic_iterator &operator--();
		basic_iterator operator--(int);

		bool operator<(const basic_iterator &other) const noexcept;
		bool operator==(const basic_iterator &other) const noexcept;
		bool operator!=(const basic_iterator &other) const noexcept { return !operator==(other); }
		bool operator>(const basic_iterator &other) const noexcept { return !operator<(other) && !operator==(other); }
		bool operator<=(const basic_iterator &other) const noexcept { return !operator>(other); }
		bool operator>=(const basic_iterator &other) const noexcept { return !operator<(other); }

	  protected:
		Block *m_block;
		size_type m_index;
	};

  public:
	struct iterator : public basic_iterator
	{
		iterator(Block *block, size_type index) noexcept : basic_iterator(block, index) {}
		iterator(const basic_iterator &other) noexcept : basic_iterator(other.m_block, other.m_index) {}
		iterator &operator=(const basic_iterator &other) noexcept;
		reference operator*() noexcept { return this->m_block->m_data[this->m_index]; }
		pointer operator->() noexcept { return &this->m_block->m_data[this->m_index]; }
	};
	struct const_iterator : public basic_iterator
	{
		const_iterator(Block *block, size_type index) noexcept : basic_iterator(block, index) {}
		const_iterator(const basic_iterator &other) noexcept : basic_iterator(other.m_block, other.m_index) {}
		const_iterator &operator=(const basic_iterator &other) noexcept;
		const_reference operator*() const noexcept { return this->m_block->m_data[this->m_index]; }
		const value_type *operator->() const noexcept { return &this->m_block->m_data[this->m_index]; }
	};

	explicit BucketStorage(size_type block_capacity = 64) :
		m_block_capacity(block_capacity), m_size(0), m_block_count(0),
		m_first_block(new Block(0, std::numeric_limits< std::uint64_t >::max()))
	{
		m_last_block = m_first_block;
	}
	BucketStorage(const BucketStorage &other);
	BucketStorage(BucketStorage &&other) noexcept;
	BucketStorage &operator=(const BucketStorage &other);
	BucketStorage &operator=(BucketStorage &&other) noexcept;

	iterator insert(value_type &&value);
	iterator insert(const value_type &value);
	iterator erase(const_iterator it);
	bool empty() const noexcept { return m_size == 0; }
	size_type size() const noexcept { return m_size; }
	size_type capacity() const noexcept { return m_block_capacity * m_block_count; }
	void shrink_to_fit();
	void clear() noexcept;
	void swap(BucketStorage< T > &other) noexcept;

	iterator end() noexcept { return iterator(m_last_block, 0); }
	iterator begin() noexcept { return iterator(m_first_block, m_first_block->m_first); };
	const_iterator end() const noexcept { return const_iterator(m_last_block, 0); }
	const_iterator begin() const noexcept { return const_iterator(m_first_block, m_first_block->m_first); };
	const_iterator cend() const noexcept { return const_iterator(m_last_block, 0); }
	const_iterator cbegin() const noexcept { return const_iterator(m_first_block, m_first_block->m_first); };
	iterator get_to_distance(iterator it, const difference_type distance);

	~BucketStorage();

  private:
	void insertAll(const BucketStorage &other);
};

template< typename T >
BucketStorage< T >::~BucketStorage()
{
	clear();
	delete m_last_block;
}

template< typename T >
void BucketStorage< T >::insertAll(const BucketStorage &other)
{
	try
	{
		for (auto it = other.begin(); it != other.end(); ++it)
		{
			insert(*it);
		}
	} catch (...)
	{
		clear();
		throw;
	}
}

template< typename T >
typename BucketStorage< T >::Block *BucketStorage< T >::getFreeBlock() noexcept
{
	Block *result = m_free_blocks.pop();
	result->resetPosition();
	return result;
}

template< typename T >
typename BucketStorage< T >::Block *BucketStorage< T >::addBlock()
{
	Block *newBlock;
	if (m_block_count == 0)
	{
		newBlock = new Block(m_block_capacity);
		m_first_block = newBlock;
	}
	else
	{
		Block *prevBlock = m_last_block->m_previous_block;
		newBlock = new Block(m_block_capacity, prevBlock->m_number + 1);
		linkBlocks(prevBlock, newBlock);
	}
	m_block_count++;
	linkBlocks(newBlock, m_last_block);
	return newBlock;
}

template< typename T >
void BucketStorage< T >::linkBlocks(BucketStorage::Block *block1, BucketStorage::Block *block2)
{
	if (block1 == nullptr && block2 == nullptr)
	{
		return;
	}
	if (block1 != nullptr)
	{
		block1->m_next_block = block2;
	}
	if (block2 != nullptr)
	{
		block2->m_previous_block = block1;
	}
}

template< typename T >
void BucketStorage< T >::swap(BucketStorage< T > &other) noexcept
{
	std::swap(*this, other);
}

template< typename T >
BucketStorage< T >::BucketStorage(BucketStorage &&other) noexcept :
	m_size(other.m_size), m_block_capacity(other.m_block_capacity), m_block_count(other.m_block_count),
	m_last_block(other.m_last_block), m_first_block(other.m_first_block), m_free_blocks(std::move(other.m_free_blocks))
{
	other.m_first_block = nullptr;
	other.m_last_block = nullptr;
}

template< typename T >
BucketStorage< T >::BucketStorage(const BucketStorage &other) :
	m_block_capacity(other.m_block_capacity), m_size(0), m_block_count(0),
	m_first_block(new Block(0, std::numeric_limits< std::uint64_t >::max()))
{
	m_last_block = m_first_block;
	insertAll(other);
}

template< typename T >
BucketStorage< T > &BucketStorage< T >::operator=(BucketStorage &&other) noexcept
{
	if (this == &other)
	{
		return *this;
	}
	clear();
	m_size = other.m_size;
	m_block_capacity = other.m_block_capacity;
	m_block_count = other.m_block_count;
	m_first_block = other.m_first_block;
	m_last_block = other.m_last_block;
	m_free_blocks = std::move(other.m_free_blocks);
	other.m_first_block = nullptr;
	other.m_last_block = nullptr;
	return *this;
}

template< typename T >
BucketStorage< T > &BucketStorage< T >::operator=(const BucketStorage &other)
{
	if (this == &other)
	{
		return *this;
	}
	clear();
	m_block_capacity = other.m_block_capacity;
	insertAll(other);
	return *this;
}

template< typename T >
void BucketStorage< T >::shrink_to_fit()
{
	if (m_size == capacity())
	{
		return;
	}
	*this = std::move(BucketStorage(*this));
}

template< typename T >
void BucketStorage< T >::clear() noexcept
{
	while (m_first_block != m_last_block)
	{
		eraseBlock(m_first_block);
	}
	m_free_blocks.clear();
	m_first_block = m_last_block;
	m_block_count = 0;
	m_size = 0;
}

template< typename T >
void BucketStorage< T >::eraseBlock(BucketStorage::Block *block) noexcept
{
	if (block->m_position != nullptr)
	{
		m_free_blocks.erase(block->m_position);
		block->resetPosition();
	}
	if (block == m_first_block)
	{
		m_first_block = block->m_next_block;
	}
	linkBlocks(block->m_previous_block, block->m_next_block);
	delete block;
	m_block_count--;
}

template< typename T >
typename BucketStorage< T >::iterator
	BucketStorage< T >::get_to_distance(BucketStorage::iterator it, const BucketStorage< T >::difference_type distance)
{
	bool negative = distance < 0;
	for (BucketStorage< T >::difference_type i = 0; i < std::abs(distance); i++)
	{
		if (negative)
		{
			--it;
		}
		else
		{
			++it;
		}
	}
	return it;
}

template< typename T >
typename BucketStorage< T >::iterator BucketStorage< T >::insert(T &&value)
{
	Block *inserting = m_size == capacity() ? addBlock() : getFreeBlock();
	size_type index;
	try
	{
		index = inserting->insert(std::move(value));
	} catch (...)
	{
		if (inserting->empty())
		{
			eraseBlock(inserting);
		}
		else
		{
			insertFreeBlock(inserting);
		}
		throw;
	}
	if (!inserting->full())
	{
		insertFreeBlock(inserting);
	}
	m_size++;
	return iterator(inserting, index);
}

template< typename T >
typename BucketStorage< T >::iterator BucketStorage< T >::insert(const T &value)
{
	Block *inserting = m_size == capacity() ? addBlock() : getFreeBlock();
	size_type index;
	try
	{
		index = inserting->insert(value);
	} catch (...)
	{
		if (inserting->empty())
		{
			eraseBlock(inserting);
		}
		else
		{
			insertFreeBlock(inserting);
		}
		throw;
	}
	if (!inserting->full())
	{
		insertFreeBlock(inserting);
	}
	m_size++;
	return iterator(inserting, index);
}

template< typename T >
typename BucketStorage< T >::iterator BucketStorage< T >::erase(BucketStorage::const_iterator it)
{
	iterator newIt(it.m_block, it.m_index);
	++newIt;
	bool pushToStack = it.m_block->full();
	it.m_block->erase(it.m_index);
	pushToStack &= !it.m_block->empty();
	if (pushToStack)
	{
		insertFreeBlock(it.m_block);
	}
	else if (it.m_block->empty())
	{
		eraseBlock(it.m_block);
	}
	m_size--;
	return newIt;
}
template< typename T >
bool BucketStorage< T >::basic_iterator::operator==(const BucketStorage::basic_iterator &other) const noexcept
{
	return m_block->m_capacity == 0 && other.m_block->m_capacity == 0 ||
		   other.m_block->m_capacity != 0 && m_block->m_number == other.m_block->m_number &&
			   m_block->m_keys[m_index] == other.m_block->m_keys[other.m_index];
}

template< typename T >
bool BucketStorage< T >::basic_iterator::operator<(const BucketStorage::basic_iterator &other) const noexcept
{
	return m_block->m_capacity != 0 &&
		   (other.m_block->m_capacity == 0 || m_block->m_number < other.m_block->m_number ||
			m_block->m_number == other.m_block->m_number && m_block->m_keys[m_index] < other.m_block->m_keys[other.m_index]);
}

template< typename T >
typename BucketStorage< T >::basic_iterator BucketStorage< T >::basic_iterator::operator--(int)
{
	basic_iterator newIt = *this;
	--(*this);
	return newIt;
}

template< typename T >
typename BucketStorage< T >::basic_iterator &BucketStorage< T >::basic_iterator::operator--()
{
	if (m_index == m_block->m_first)
	{
		if (m_block->m_previous_block == nullptr)
		{
			throw std::out_of_range("attempted to decrement begin() iterator");
		}
		m_block = m_block->m_previous_block;
		m_index = m_block->m_last;
	}
	else
	{
		m_index = m_block->backward(m_index);
	}
	return *this;
}

template< typename T >
typename BucketStorage< T >::basic_iterator BucketStorage< T >::basic_iterator::operator++(int)
{
	basic_iterator newIt = *this;
	++(*this);
	return newIt;
}

template< typename T >
typename BucketStorage< T >::basic_iterator &BucketStorage< T >::basic_iterator::operator++()
{
	if (m_index != m_block->m_last)
	{
		m_index = m_block->forward(m_index);
	}
	else
	{
		if (m_block->m_next_block == nullptr)
		{
			throw std::out_of_range("attempted to increment end() iterator");
		}
		m_block = m_block->m_next_block;
		m_index = m_block->m_first;
	}
	return *this;
}

template< typename T >
typename BucketStorage< T >::iterator &BucketStorage< T >::iterator::operator=(const BucketStorage::basic_iterator &other) noexcept
{
	this->m_block = other.m_block;
	this->m_index = other.m_index;
}

template< typename T >
typename BucketStorage< T >::const_iterator &
	BucketStorage< T >::const_iterator::operator=(const BucketStorage::basic_iterator &other) noexcept
{
	this->m_block = other.m_block;
	this->m_index = other.m_index;
}

template< typename T >
typename BucketStorage< T >::size_type BucketStorage< T >::Block::erase(BucketStorage< T >::size_type index)
{
	m_deleted.push(index);
	m_data[index].~T();
	m_size--;
	if (index == m_last)
	{
		m_last = m_prev_next[m_last].m_first;
		return m_capacity + 1;
	}
	if (index == m_first)
	{
		m_first = m_prev_next[m_first].m_second;
		return m_first;
	}
	m_prev_next[m_prev_next[index].m_first].m_second = m_prev_next[index].m_second;
	m_prev_next[m_prev_next[index].m_second].m_first = m_prev_next[index].m_first;
	return m_prev_next[index].m_second;
}

template< typename T >
typename BucketStorage< T >::size_type BucketStorage< T >::Block::insert(const T &value)
{
	bool fromDeleted = m_deleted.empty();
	size_type current = fromDeleted ? m_size : m_deleted.pop();
	try
	{
		new (m_data + current) T(value);
	} catch (...)
	{
		if (fromDeleted)
		{
			m_deleted.push(current);
		}
		throw;
	}
	m_prev_next[m_last].m_second = current;
	m_prev_next[current].m_second = current;
	m_prev_next[current].m_first = m_last;
	m_keys[current] = m_keys[m_last] + 1;
	m_last = current;
	m_size++;
	return current;
}

template< typename T >
typename BucketStorage< T >::size_type BucketStorage< T >::Block::insert(T &&value)
{
	bool fromDeleted = m_deleted.empty();
	size_type current = fromDeleted ? m_size : m_deleted.pop();
	try
	{
		new (m_data + current) T(std::move(value));
	} catch (...)
	{
		if (fromDeleted)
		{
			m_deleted.push(current);
		}
		throw;
	}
	m_prev_next[m_last].m_second = current;
	m_prev_next[current].m_second = current;
	m_prev_next[current].m_first = m_last;
	m_keys[current] = m_keys[m_last] + 1;
	m_last = current;
	m_size++;
	return current;
}

template< typename T >
BucketStorage< T >::Block::~Block()
{
	auto it = m_first;
	for (auto i = 0; i < m_size; i++)
	{
		m_data[it].~T();
		it = m_prev_next[it].m_second;
	}
	operator delete[](m_data);
	delete[] m_prev_next;
	delete[] m_keys;
}

template< typename T >
BucketStorage< T >::Block::Block(size_type capacity, std::uint64_t number) :
	m_size(0), m_capacity(capacity), m_first(0), m_last(0), m_position(nullptr), m_number(number),
	m_previous_block(nullptr), m_next_block(nullptr)
{
	m_data = static_cast< pointer >(operator new[](sizeof(T) * capacity));
	m_keys = nullptr;
	m_prev_next = nullptr;
	try
	{
		m_keys = new std::uint64_t[capacity];
		m_keys[0] = std::numeric_limits< std::uint64_t >::max();
		m_prev_next = new Pair< size_type, size_type >[capacity];
	} catch (const std::bad_alloc &e)
	{
		delete m_keys;
		operator delete[](m_data);
		throw;
	}
}
