#ifndef PACE_INDETERMINATE
#define PACE_INDETERMINATE

#include "Cumulative.hpp"

namespace pace {
  namespace details {
    namespace behaviors {
      template<typename Base, typename /* prefab::BasicBar<...> */ Derived>
      class Indeterminate : public Base {
        template<typename, typename>
        friend class Quantitative;

        PACE__NODISCARD PACE__FORCEINLINE bool test_completion() const noexcept
        {
          return this->task_end_ > 0 && this->task_cnt_.load( std::memory_order_relaxed ) >= this->task_end_;
        }

      protected:
        Indeterminate()                               = default;
        Indeterminate( Indeterminate&& )              = default;
        Indeterminate& operator=( Indeterminate&& ) & = default;
        ~Indeterminate()                              = default;

      public:
        using Base::Base;
      };
    } // namespace behaviors

    PACE__INHERIT_REGISTER( behaviors::Indeterminate, behaviors::Cumulative );
  } // namespace details
} // namespace pace

#endif
