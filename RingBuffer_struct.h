#pragma once
/*
	# Ring Buffer Structures (Library)
	By Joseph Juma

	## Version
	v1.0.0

	## About
	A single-header library implementing a `RingBuffer` template interface,
	a single-thread safe `SingleThreadRingBuffer<T>` derived teplate, and
	another multithreading safe `ThreadSafeRingBuffer<T>` template class.

	This library was specifically approached from the purpose of improving
	a logging implementation.

	## License - MIT
	Copyright 2026 Joseph Juma

	Permission is hereby granted, free of charge, to any person obtaining a copy of
	this software and associated documentation files (the “Software”), to deal in
	the Software without restriction, including without limitation the rights to
	use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
	of the Software, and to permit persons to whom the Software is furnished to do
	so, subject to the following conditions:

	The above copyright notice and this permission notice shall be included in all
	copies or substantial portions of the Software.

	THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
	SOFTWARE.

	## LLM Disclosure

	-	An LLM was employed for code review, and spot-checking specifically
		for multithreading related bugs.
*/
#ifndef RING_BUFFER_STRUCT__H
#define RING_BUFFER_STRUCT__H

/* Deps */
#include <cstdlib>
#include <cstdint>
#include <initializer_list>
#include <vector>
#include <utility>
#include <mutex>

/* Macros */

// Pointer Deletion Macros
#ifndef SAFE_DELETE_POINTER
#define SAFE_DELETE_POINTER(ptr) if(ptr != 0)\
{\
	delete ptr;\
	ptr = 0;\
}
#endif
#ifndef SAFE_DELETE_ARRAY
#define SAFE_DELETE_ARRAY(arr) if(arr != 0)\
{\
	delete[] arr;\
	arr = 0;\
}
#endif

// Pointer Comparison Macros
#ifndef GET_LOWER_POINTER
#define GET_LOWER_POINTER(A, B) \
	(((uint64_t)(A) < (uint64_t)(B))? A : B)
#endif
#ifndef GET_HIGHER_POINTER
#define GET_HIGHER_POINTER(A, B) \
	(((uint64_t)(A) > (uint64_t)(B))? A : B)
#endif

#ifndef CHECK_ARE_SAME_POINTER
#define CHECK_ARE_SAME_POINTER(ptr1, ptr2)\
	(ptr1 == ptr2)
#endif
#ifndef CHECK_ARE_SAME_OBJECT
#define CHECK_ARE_SAME_OBJECT(A, B)\
	((&A) == (&B))
#endif

/* Structures */
template <typename T>
struct RingBuffer
{
	/*
		# Ring Buffer (interface)

		## About
		An abstract base-class interface for statically sized ring-buffer
		structures.
	*/

	/* Static Methods */

	// Index Methods
	inline static constexpr uint32_t calculateOffsetIndex(uint32_t _value, uint32_t _offset, uint32_t _size) noexcept
	{
		return ((static_cast<uint64_t>(_value) + _offset) % _size);
	};

	// Pointer Index Methods
	inline static constexpr uint32_t incrementPointerIndex(uint32_t _value, uint32_t _size) noexcept
	{
		return (_value == (_size - 1)) ? 0 : (_value + 1);
	};
	inline static constexpr uint32_t decrementPointerIndex(uint32_t _value, uint32_t _size) noexcept
	{
		return (_value > 0) ? (_value - 1) : (_size - 1);
	};

	// Null Value Methods
	inline static T defaultValue()
	{
		return T();
	};

	/* Methods */

	// Constructors & Destructor
	virtual ~RingBuffer() = default;

	// Size Methods
	virtual size_t size() const = 0;
	virtual size_t capacity() const = 0;

	// Access Operators
	virtual T& operator[](const uint32_t i) = 0;
	virtual T operator[](const uint32_t i) const = 0;

	// Validation Methods
	virtual bool isAllocated() const = 0;
	virtual bool isEmpty() const = 0;
	virtual bool isFull() const = 0;

	// Element Methods
	virtual void pushFront(const T& _value) = 0;
	virtual void pushFront(T&& _value) = 0;

	virtual void pushBack(const T& _value) = 0;
	virtual void pushBack(T&& _value) = 0;

	virtual void popFront() = 0;
	virtual void popBack() = 0;

	// Clearing Methods
	virtual void clear() = 0;
	virtual void clearFull() = 0;
};

template <typename T>
struct SingleThreadRingBuffer : RingBuffer<T>
{
	/*
		# Single-Thread Ring Buffer (struct)

		## About
		A statically sized ring-buffer structure for use in single threads.

		## Notes - Known Bugs, Gotchas or Intended Undefined Behavior
		
		-	Using the access operator on an unallocated buffer should break.

		-	If an exception other than std::bad_alloc occurs in the
			copy-constructor, it will break.

		-	If clear is called, reference counted pointers can still be
			left in the buffer, inflating the ref count. For full wipes,
			clearFull should be used.
	*/

	/* Elements */
	T* elements;
	uint32_t head;
	uint32_t tail;

	uint32_t allocated;
	uint32_t length;

	/* Methods */

	// Constructors & Destructor
	SingleThreadRingBuffer() : elements(0), head(0), tail(0), allocated(0), length(0)
	{};
	SingleThreadRingBuffer(uint32_t _size) : SingleThreadRingBuffer()
	{
		if (_size > 0)
		{
			this->allocateMemory(_size);
		};
	};
	SingleThreadRingBuffer(const SingleThreadRingBuffer<T>& _src) : SingleThreadRingBuffer()
	{
		if (_src.isAllocated())
		{
			if (this->allocateMemory(_src.capacity()) == 0)
			{
				// Set the correct pointer indices.
				this->head = _src.head;
				this->tail = _src.tail;

				try
				{
					// Copy each element over.
					for (size_t i = 0; i < _src.size(); i++)
					{
						(*this)[i] = _src[i];
					};

					// Update the size.
					this->length = _src.size();
				}
				catch (std::bad_alloc) // @note: if uncaught a bug can arise here.
				{
					this->freeMemory();
					throw;
				};
			};
		};
	};
	SingleThreadRingBuffer(SingleThreadRingBuffer<T>&& _src) : SingleThreadRingBuffer()
	{
		this->elements = _src.elements;
		this->head = _src.head;
		this->tail = _src.tail;
		this->allocated = _src.allocated;
		this->length = _src.length;

		_src.elements = 0;
		_src.head = 0;
		_src.tail = 0;
		_src.allocated = 0;
		_src.length = 0;
	};
	virtual ~SingleThreadRingBuffer()
	{
		this->freeMemory();
	};

	// Assignment Operators
	inline SingleThreadRingBuffer<T>& operator=(const SingleThreadRingBuffer<T>& _src)
	{
		return this->copy(_src);
	};
	inline SingleThreadRingBuffer<T>& operator=(SingleThreadRingBuffer<T>&& _src)
	{
		return this->move(std::move(_src));
	};

	// Assignment Methods
	inline SingleThreadRingBuffer<T>& copy(const SingleThreadRingBuffer<T>& _src)
	{
		// If passed itself, do nothing.
		if (CHECK_ARE_SAME_OBJECT((*this), _src))
		{
			return (*this);
		};

		// If memory is allocated, clean it up.
		if (this->isAllocated())
		{
			this->freeMemory();
		};

		// If _src is allocated,
		if (_src.isAllocated())
		{
			// Allocate memory.
			if (this->allocateMemory(_src.capacity()) == 0)
			{
				// Set the correct pointer indices.
				this->head = _src.head;
				this->tail = _src.tail;

				try
				{
					// Copy each element over.
					for (size_t i = 0; i < _src.size(); i++)
					{
						(*this)[i] = _src[i];
					};

					// Update the size.
					this->length = _src.size();
				}
				catch (std::bad_alloc) // @note: if uncaught a bug can arise here.
				{
					this->freeMemory();
					throw;
				};
			};
		};

		// Return this.
		return (*this);
	};
	inline SingleThreadRingBuffer<T>& move(SingleThreadRingBuffer<T>&& _src)
	{
		// If the same object, return w/o doing anything.
		if (CHECK_ARE_SAME_OBJECT((*this), _src))
		{
			return (*this);
		};

		// Clear any prior memory.
		this->freeMemory();

		// Assign everything to this ThreadSafeRingBuffer.
		this->elements = _src.elements;
		this->head = _src.head;
		this->tail = _src.tail;
		this->allocated = _src.allocated;
		this->length = _src.length;

		// Clear the old ThreadSafeRingBuffer.
		_src.elements = 0;
		_src.head = 0;
		_src.tail = 0;
		_src.allocated = 0;
		_src.length = 0;

		// Return
		return (*this);
	};

	// Memory Management Methods
	inline int8_t allocateMemory(uint32_t allocationSize)
	{
		if ((allocationSize > 0) && (this->elements == 0))
		{
			try
			{
				// Allocate memory.
				this->elements = new T[allocationSize];

				// Setup the sizes.
				this->allocated = allocationSize;
				this->length = 0;

				// Setup the pointers.
				this->head = 0;
				this->tail = 0;

				// Success!
				return 0;
			}
			catch (std::bad_alloc)
			{
				return -2;
			};
		};

		return -1;
	};
	inline int8_t freeMemory()
	{
		if (this->isAllocated())
		{
			// Zero the bound pointers.
			this->head = 0;
			this->tail = 0;

			// Delete the memory.
			delete[] this->elements;
			this->elements = 0;

			// Zero the sizes.
			this->allocated = 0;
			this->length = 0;

			// Success!
			return 0;
		};

		return -1;
	}

	// Size Methods
	inline size_t size() const noexcept
	{
		return length;
	};
	inline size_t capacity() const noexcept
	{
		return allocated;
	};

	// Access Operators
	inline T& operator[](const uint32_t i)
	{
		return this->elements[RingBuffer<T>::calculateOffsetIndex(tail, i, this->allocated)];
	};
	inline T operator[](const uint32_t i) const
	{
		return this->elements[RingBuffer<T>::calculateOffsetIndex(tail, i, this->allocated)];
	};

	// Validation Methods
	inline bool isAllocated() const
	{
		return (this->elements != 0);
	};
	inline bool isEmpty() const
	{
		return (this->length == 0);
	};
	inline bool isFull() const
	{
		return (this->length == this->allocated);
	};

	// Element Methods
	inline void pushFront(const T& _value)
	{
		if (!this->isAllocated())
		{
			return;
		};

		// Calculate the new tail index.
		uint32_t newTail = 0;

		// If the buffer's empty,
		if (length == 0)
		{
			this->elements[tail] = _value;	// @note: If this throws, buffer remains in a valid state.
			this->length += 1;
		}
		// Else, if the buffer has room to grow,
		else if (this->length < this->allocated)
		{
			newTail = RingBuffer<T>::decrementPointerIndex(this->tail, this->allocated);
			this->elements[newTail] = _value; // @note: If this throws, buffer remains in a valid state.
			this->tail = newTail;
			this->length += 1;
		}
		// Otherwise, if the buffer is inelastic,
		else
		{
			// Update the tail value.
			newTail = RingBuffer<T>::decrementPointerIndex(this->tail, this->allocated);
			this->elements[newTail] = _value; // @note: If this throws, buffer remains in a valid state.

			// Update the pointer indices.
			this->head = RingBuffer<T>::decrementPointerIndex(this->head, this->allocated);
			this->tail = newTail;
		};
	};
	inline void pushFront(T&& _value)
	{
		if (!this->isAllocated())
		{
			return;
		};

		// Calculate the new tail index.
		uint32_t newTail = 0;

		// If the buffer's empty,
		if (length == 0)
		{
			this->elements[tail] = std::move(_value);	// @note: If this throws, buffer remains in a valid state.
			this->length += 1;
		}
		// Else, if the buffer has room to grow,
		else if (this->length < this->allocated)
		{
			newTail = RingBuffer<T>::decrementPointerIndex(this->tail, this->allocated);
			this->elements[newTail] = std::move(_value); // @note: If this throws, buffer remains in a valid state.
			this->tail = newTail;
			this->length += 1;
		}
		// Otherwise, if the buffer is inelastic,
		else
		{
			// Update the tail value.
			newTail = RingBuffer<T>::decrementPointerIndex(this->tail, this->allocated);
			this->elements[newTail] = std::move(_value); // @note: If this throws, buffer remains in a valid state.

			// Update the pointer indices.
			this->head = RingBuffer<T>::decrementPointerIndex(this->head, this->allocated);
			this->tail = newTail;
		};
	};

	inline void pushBack(const T& _value)
	{
		if (!this->isAllocated())
		{
			return;
		};

		// Calculate the new head.
		uint32_t newHead = 0;

		// If the buffer's empty,
		if (length == 0)
		{
			this->elements[head] = _value; // @note: If this throws, buffer remains in a valid state.
			this->length += 1;
		}
		// Else, if the buffer has room to grow,
		else if (this->length < this->allocated)
		{
			newHead = RingBuffer<T>::incrementPointerIndex(this->head, this->allocated);
			this->elements[newHead] = _value; // @note: If this throws, buffer remains in a valid state.
			this->head = newHead;
			this->length += 1;
		}
		// Otherwise, if the buffer is inelastic,
		else
		{
			// Update the head value.
			newHead = RingBuffer<T>::incrementPointerIndex(this->head, this->allocated);
			this->elements[newHead] = _value; // @note: If this throws, buffer remains in a valid state.

			// Update the pointer indices.
			this->tail = RingBuffer<T>::incrementPointerIndex(this->tail, this->allocated);
			this->head = newHead;
		};

		/*
			@note

			At start, head & tail are both 0.

			-	You can't decrement head (e.g. pop_back)
			-	You can't increment tail (e.g. pop_front)
			-	You can increment head (e.g. push_back)
			-	You can decrement tail (e.g. push_front)

			But if we push to front/back n-times (where n is the buffer size),
			then it winds up with both pointers at the same index again. This
			time though, things are a bit different.

			-	If you push, both pointers move and the size stays the same.
			-	You can only pop_back or pop_front to change size.

			Overall,

			-	Pop functions should do nothing if size is 0.
			-	Push functions should just shift everything if the size is max.
		*/
	};
	inline void pushBack(T&& _value)
	{
		if (!this->isAllocated())
		{
			return;
		};

		// Calculate the new head.
		uint32_t newHead = 0;

		// If the buffer's empty,
		if (length == 0)
		{
			this->elements[head] = std::move(_value); // @note: If this throws, buffer remains in a valid state.
			this->length += 1;
		}
		// Else, if the buffer has room to grow,
		else if (this->length < this->allocated)
		{
			newHead = RingBuffer<T>::incrementPointerIndex(this->head, this->allocated);
			this->elements[newHead] = std::move(_value); // @note: If this throws, buffer remains in a valid state.
			this->head = newHead;
			this->length += 1;
		}
		// Otherwise, if the buffer is inelastic,
		else
		{
			// Update the head value.
			newHead = RingBuffer<T>::incrementPointerIndex(this->head, this->allocated);
			this->elements[newHead] = std::move(_value); // @note: If this throws, buffer remains in a valid state.

			// Update the pointer indices.
			this->tail = RingBuffer<T>::incrementPointerIndex(this->tail, this->allocated);
			this->head = newHead;
		};
	};

	inline void popFront()
	{
		if (!this->isAllocated())
		{
			return;
		};

		// If the length is 1,
		if (length == 1)
		{
			this->elements[tail] = RingBuffer<T>::defaultValue();
			this->length -= 1;
		}
		// Else, if the length is greater than 1,
		else if (length > 1)
		{
			this->elements[tail] = RingBuffer<T>::defaultValue();
			this->tail = RingBuffer<T>::incrementPointerIndex(this->tail, this->allocated);
			length -= 1;
		};
	};
	inline void popBack()
	{
		if (!this->isAllocated())
		{
			return;
		};

		// If the length is 1,
		if (length == 1)
		{
			this->elements[head] = RingBuffer<T>::defaultValue();
			this->length -= 1;
		}
		// Else, if the length is greater than 1,
		else if (length > 1)
		{
			this->elements[head] = RingBuffer<T>::defaultValue();
			this->head = RingBuffer<T>::decrementPointerIndex(this->head, this->allocated);
			length -= 1;
		};
	};

	// Clearing Methods
	inline void clear()
	{
		/*
			## Description
			Marks the buffer as empty.

			## Notes
			-	Keep in mind, this only invalidates the current 0 element. So,
				if you're using ref-counted values this can leave them behind
				in memory. To mitigate this, use clearFull, not this.
		*/

		if (!this->isAllocated())
		{
			return;
		};

		this->elements[tail] = RingBuffer<T>::defaultValue(); // @note: If this throws, buffer remains in a valid(ish) state.
		this->tail = this->head;
		this->length = 0;
	};
	inline void clearFull()
	{
		/*
			Clears out every value from this buffer. This iterates through and
			overwrites every existing value, so this should only be used if you
			need it to do things like void counted refs.
		*/

		if (!this->isAllocated())
		{
			return;
		};

		for (uint32_t i = 0; i < this->capacity(); i++)
		{
			this->elements[i] = RingBuffer<T>::defaultValue();
		};

		this->tail = this->head;
		this->length = 0;
	};
};

template <typename T>
struct ThreadSafeRingBuffer : RingBuffer<T>
{
	/*
		# Thread Safe Ring Buffer (struct)

		## About
		A thread-safe statically sized ring-buffer structure.

		## Notes
		-	I HATE multithreading. It's obtuse, makes worse code and produces
			bug hydras.
	*/

	/* Elements */
	SingleThreadRingBuffer<T> buffer;
	mutable std::mutex ringBufferMutex;

	/* Methods */

	// Constructors & Destructor
	ThreadSafeRingBuffer() : buffer()
	{};
	ThreadSafeRingBuffer(uint32_t _size) : buffer(_size)
	{};
	ThreadSafeRingBuffer(const ThreadSafeRingBuffer<T>& _src) : ThreadSafeRingBuffer()
	{
		std::lock_guard<std::mutex> lock(_src.ringBufferMutex);
		this->buffer.copy(_src.buffer);
	};
	ThreadSafeRingBuffer(ThreadSafeRingBuffer<T>&& _src) : ThreadSafeRingBuffer()
	{
		std::lock_guard<std::mutex> lock(_src.ringBufferMutex);
		this->buffer.move(std::move(_src.buffer));
	};
	virtual ~ThreadSafeRingBuffer()
	{};

	// Assignment Operators
	inline ThreadSafeRingBuffer<T>& operator=(const ThreadSafeRingBuffer<T>& _src)
	{
		return this->copy(_src);
	};
	inline ThreadSafeRingBuffer<T>& operator=(ThreadSafeRingBuffer<T>&& _src)
	{
		return this->move(std::move(_src));
	};

	// Assignment Methods
	inline ThreadSafeRingBuffer<T>& copy(const ThreadSafeRingBuffer<T>& _src)
	{
		// If the same object, return w/o doing anything.
		if (CHECK_ARE_SAME_OBJECT((*this), _src))
		{
			return (*this);
		};

		// Acquire order-safe locks.
		std::lock_guard<std::mutex> lock1(GET_LOWER_POINTER(this, &_src)->ringBufferMutex);
		std::lock_guard<std::mutex> lock2(GET_HIGHER_POINTER(this, &_src)->ringBufferMutex);

		// Create a temporary buffer.
		SingleThreadRingBuffer<T> _tmp;

		// Copy _src into the buffer.
		_tmp.copy(_src.buffer);

		// If there was an error while copying,
		if (_src.buffer.isAllocated() && !_tmp.isAllocated())
		{
			return (*this);
		};

		// Otherwise it's safe to move _tmp to this.
		this->buffer.move(std::move(_tmp));

		// Return this.
		return (*this);
	};
	inline ThreadSafeRingBuffer<T>& move(ThreadSafeRingBuffer<T>&& _src)
	{
		// If the same object, return w/o doing anything.
		if (CHECK_ARE_SAME_OBJECT((*this), _src))
		{
			return (*this);
		};

		// Acquire order-safe locks.
		std::lock_guard<std::mutex> lock1(GET_LOWER_POINTER(this, &_src)->ringBufferMutex);
		std::lock_guard<std::mutex> lock2(GET_HIGHER_POINTER(this, &_src)->ringBufferMutex);

		// Move _src.buffer into this buffer.
		this->buffer.move(std::move(_src.buffer));

		// Return this.
		return (*this);
	};

	// Memory Management Methods
	inline int8_t allocateMemory(uint32_t allocationSize)
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.allocateMemory(allocationSize);
	};
	inline int8_t freeMemory()
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.freeMemory();
	};

	// Size Methods
	inline size_t size() const
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.size();
	};
	inline size_t capacity() const
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.capacity();
	};

	// Access Operators
	inline T& operator[](const uint32_t i)
	{
		return this->buffer[i];
	};
	inline T operator[](const uint32_t i) const
	{
		return this->buffer[i];
	};

	// Validation Methods
	inline bool isAllocated() const
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.isAllocated();
	};
	inline bool isEmpty() const
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.isEmpty();
	};
	inline bool isFull() const
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		return this->buffer.isFull();
	};

	// Element Methods
	inline void pushFront(const T& _value)
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.pushFront(_value);
	};
	inline void pushFront(T&& _value)
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.pushFront(std::move(_value));
	};

	inline void pushBack(const T& _value)
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.pushBack(_value);
	};
	inline void pushBack(T&& _value)
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.pushBack(std::move(_value));
	};

	inline void popFront()
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.popFront();
	};
	inline void popBack()
	{
		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.popBack();
	};

	// Clearing Methods
	inline void clear()
	{
		/*
			## Description
			Marks the buffer as empty.

			## Notes
			-	Keep in mind, this only invalidates the current 0 element. So,
				if you're using ref-counted values this can leave them behind
				in memory. To mitigate this, use clearFull, not this.
		*/

		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.clear();
	};
	inline void clearFull()
	{
		/*
			Clears out every value from this buffer. This iterates through and
			overwrites every existing value, so this should only be used if you
			need it to do things like void counted refs.
		*/

		std::lock_guard<std::mutex> lock(ringBufferMutex);
		this->buffer.clearFull();
	};
};

/* Specialized Static Methods */
template <>
inline uint32_t RingBuffer<uint32_t>::defaultValue()
{
	return 0;
};

#endif