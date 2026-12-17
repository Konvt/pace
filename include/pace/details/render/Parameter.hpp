#ifndef PACE_PARAMETER
#define PACE_PARAMETER

#include "../core/Core.hpp"
#include "../core/Types.hpp"
#include <chrono>

namespace pace {
  namespace details {
    namespace render {
      struct Parameter {
        std::uint64_t task_quota;
        std::uint64_t completed_task;
        std::int64_t delta_task;

        std::chrono::nanoseconds elapsed_time;
        std::chrono::nanoseconds delta_time; // equals 0 if it's the first frame

        types::Float progress_ratio = 0;

        std::uint32_t frame_count;
        bool style_off;

        Parameter( std::uint64_t quota,
                   std::uint64_t completed,
                   std::uint64_t recent_completed,
                   std::chrono::steady_clock::time_point start_time,
                   std::chrono::steady_clock::time_point last_time,
                   std::chrono::steady_clock::time_point current_time,
                   std::uint32_t frames,
                   bool sty_off ) noexcept
          : task_quota { quota }
          , completed_task { completed }
          , delta_task { static_cast<std::int64_t>( completed )
                         - static_cast<std::int64_t>( recent_completed ) }
          , elapsed_time { current_time - start_time }
          , delta_time { current_time - last_time }
          , frame_count { frames }
          , style_off { sty_off }
        {
          PACE__TRUST( completed_task <= task_quota );
          PACE__ASSERT( start_time <= current_time );
          PACE__ASSERT( last_time <= current_time );
          if ( task_quota > 0 )
            progress_ratio = static_cast<types::Float>( completed_task ) / task_quota;
          PACE__ASSERT( progress_ratio >= 0.0 );
          PACE__ASSERT( progress_ratio <= 1.0 );
        }
        Parameter( std::uint64_t quota,
                   std::uint64_t completed,
                   std::uint64_t recent_completed,
                   std::chrono::steady_clock::time_point start_time,
                   std::chrono::steady_clock::time_point last_time,
                   std::chrono::steady_clock::time_point current_time,
                   bool sty_off ) noexcept
          : Parameter( quota, completed, recent_completed, start_time, last_time, current_time, 0, sty_off )
        {}

        PACE__NODISCARD constexpr bool initial() const noexcept
        { return delta_time == std::chrono::nanoseconds::zero(); }
      };
    } // namespace render
  } // namespace details
} // namespace pace

#endif
