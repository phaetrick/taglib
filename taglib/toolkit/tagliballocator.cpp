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

namespace TagLib {

  namespace {
    std::atomic<MallocFunction> mallocFunction{nullptr};
    std::atomic<ReallocFunction> reallocFunction{nullptr};
    std::atomic<FreeFunction> freeFunction{nullptr};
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
    const MallocFunction fn = mallocFunction.load(std::memory_order_acquire);
    if (fn)
      return fn(size ? size : 1);
    return std::malloc(size ? size : 1);
  }

  void *memoryReallocate(void *ptr, std::size_t size)
  {
    const ReallocFunction fn = reallocFunction.load(std::memory_order_acquire);
    if (fn)
      return fn(ptr, size ? size : 1);
    return std::realloc(ptr, size ? size : 1);
  }

  void memoryFree(void *ptr)
  {
    if (!ptr)
      return;
    const FreeFunction fn = freeFunction.load(std::memory_order_acquire);
    if (fn)
      fn(ptr);
    else
      std::free(ptr);
  }

} // namespace TagLib
