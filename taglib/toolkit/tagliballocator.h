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

#ifndef TAGLIB_ALLOCATOR_H
#define TAGLIB_ALLOCATOR_H

#include <cstddef>
#include <cstdlib>
#include <memory>
#include <type_traits>
#include <utility>

#include "taglib_export.h"

namespace TagLib {

  /**
   * Allocation callback used by TagLib's internal containers.
   *
   * The returned block must be aligned for any fundamental type.
   */
  using MallocFunction = void *(*)(std::size_t size);

  /**
   * Reallocation callback used by TagLib's internal containers.
   */
  using ReallocFunction = void *(*)(void *ptr, std::size_t size);

  /**
   * Free callback used by TagLib's internal containers.
   */
  using FreeFunction = void (*)(void *ptr);

  /**
   * Install custom memory allocation functions.
   *
   * The callbacks must be thread-safe and remain valid until replaced or
   * reset. Install them before using TagLib. Passing nullptr for all three
   * callbacks restores the system allocator.
   */
  TAGLIB_EXPORT void setMemoryFunctions(MallocFunction mallocFn,
                                        ReallocFunction reallocFn,
                                        FreeFunction freeFn);

  TAGLIB_EXPORT void *memoryAllocate(std::size_t size);
  TAGLIB_EXPORT void *memoryReallocate(void *ptr, std::size_t size);
  TAGLIB_EXPORT void memoryFree(void *ptr);

  /**
   * STL allocator backed by TagLib's installed memory functions.
   */
  template <typename T>
  class Allocator
  {
  public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using propagate_on_container_move_assignment = std::true_type;
    using is_always_equal = std::true_type;

    template <typename U>
    struct rebind { using other = Allocator<U>; };

    Allocator() noexcept = default;

    template <typename U>
    Allocator(const Allocator<U> &) noexcept {}

    T *allocate(size_type count)
    {
      if (count > max_size())
        throw std::bad_alloc();
      void *ptr = memoryAllocate(count * sizeof(T));
      if (!ptr)
        throw std::bad_alloc();
      return static_cast<T *>(ptr);
    }

    void deallocate(T *ptr, size_type) noexcept
    {
      memoryFree(ptr);
    }

    size_type max_size() const noexcept
    {
      return std::allocator_traits<std::allocator<T>>::max_size(std::allocator<T>());
    }

    template <typename U>
    bool operator==(const Allocator<U> &) const noexcept { return true; }

    template <typename U>
    bool operator!=(const Allocator<U> &) const noexcept { return false; }
  };

  template <typename T, typename... Args>
  std::shared_ptr<T> makeShared(Args &&...args)
  {
    return std::allocate_shared<T>(Allocator<T>(), std::forward<Args>(args)...);
  }

} // namespace TagLib

#endif
