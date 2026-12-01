/***************************************************************************
    copyright            : (C) 2026 by the TagLib contributors
 ***************************************************************************/

/***************************************************************************
 *   This library is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU Lesser General Public License version   *
 *   2.1 as published by the Free Software Foundation.                     *
 *                                                                         *
 *   This library is distributed in the hope that it will be useful, but   *
 *   WITHOUT ANY WARRANTY; without even the implied warranty of            *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU     *
 *   Lesser General Public License for more details.                       *
 ***************************************************************************/

#include "tagliballocator.h"

#include <atomic>
#include <cstdlib>
#include <cstring>

#if defined(_MSC_VER)
#include <malloc.h>
#endif

namespace TagLib {

  namespace {
    constexpr std::size_t kHeaderSize = 64;
    constexpr std::uint64_t kHeaderMagic = 0x544c504f4f4c3031ull;

    struct alignas(64) Header {
      std::uint64_t magic = kHeaderMagic;
      std::size_t size = 0;
      MallocFunction mallocFn = nullptr;
      ReallocFunction reallocFn = nullptr;
      FreeFunction freeFn = nullptr;
      bool usedHook = false;
    };

    std::atomic<MallocFunction> mallocFunction{nullptr};
    std::atomic<ReallocFunction> reallocFunction{nullptr};
    std::atomic<FreeFunction> freeFunction{nullptr};

    void *systemAllocate(std::size_t size)
    {
#if defined(_MSC_VER)
      return _aligned_malloc(size, 64);
#else
      void *ptr = nullptr;
      if (posix_memalign(&ptr, 64, size) != 0)
        return nullptr;
      return ptr;
#endif
    }

    void systemFree(void *ptr)
    {
#if defined(_MSC_VER)
      _aligned_free(ptr);
#else
      std::free(ptr);
#endif
    }

    Header *headerOf(void *ptr)
    {
      return reinterpret_cast<Header *>(static_cast<char *>(ptr) - kHeaderSize);
    }
  } // namespace

  void setMemoryFunctions(MallocFunction mallocFn,
                          ReallocFunction reallocFn,
                          FreeFunction freeFn)
  {
    mallocFunction.store(mallocFn, std::memory_order_release);
    reallocFunction.store(reallocFn, std::memory_order_release);
    freeFunction.store(freeFn, std::memory_order_release);
  }

  void *memoryAllocate(std::size_t size)
  {
    if (size == 0)
      size = 1;
    const MallocFunction mallocFn = mallocFunction.load(std::memory_order_acquire);
    const bool usedHook = mallocFn != nullptr;
    void *raw = usedHook ? mallocFn(size + kHeaderSize)
                         : systemAllocate(size + kHeaderSize);
    if (!raw)
      return nullptr;
    auto *header = new (raw) Header;
    header->size = size;
    header->mallocFn = mallocFn;
    header->reallocFn = reallocFunction.load(std::memory_order_acquire);
    header->freeFn = freeFunction.load(std::memory_order_acquire);
    header->usedHook = usedHook;
    return static_cast<char *>(raw) + kHeaderSize;
  }

  void *memoryReallocate(void *ptr, std::size_t size)
  {
    if (!ptr)
      return memoryAllocate(size);
    if (size == 0) {
      memoryFree(ptr);
      return nullptr;
    }
    Header *header = headerOf(ptr);
    if (header->magic != kHeaderMagic)
      return nullptr;
    if (size <= header->size) {
      header->size = size;
      return ptr;
    }
    void *fresh = memoryAllocate(size);
    if (!fresh)
      return nullptr;
    std::memcpy(fresh, ptr, header->size);
    memoryFree(ptr);
    return fresh;
  }

  void memoryFree(void *ptr)
  {
    if (!ptr)
      return;
    Header *header = headerOf(ptr);
    if (header->magic != kHeaderMagic)
      return;
    const bool usedHook = header->usedHook;
    const FreeFunction freeFn = header->freeFn;
    header->magic = 0;
    if (usedHook && freeFn)
      freeFn(header);
    else
      systemFree(header);
  }

} // namespace TagLib
