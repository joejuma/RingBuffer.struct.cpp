# C++ Ring Buffer Structures (Library)
By Joseph Juma

## Version
v1.0.0

## About
A single-header C++14 library implementing a collection of ring-buffer
structures. These are statically-sized heap-allocated containers which
allow for quick pushes, and loop-around when filled, allowing continued
rewrites without overflow or reallocation.

## Usage
To use this library is simple enough.

1. Download `RingBuffer_struct.h`
2. Include it in your project where you want to use it.
3. For single-thread applications, instantiate using `SingleThreadRingBuffer<T>`.
4. For multi-thread applications, instantiate using `ThreadSafeRingBuffer<T>` instead.
5. You can use these as an efficient ring-buffer container.

## License
This software is provided under the MIT license. Please see `LICENSE.md` for
more information.

## LLM Disclosure
-	An LLM was employed for code review, and spot-checks for logic bugs
    in multithreaded code.

-   An LLM was used to generate `llms-full.txt`.