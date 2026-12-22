#ifndef PACE_INDETERMINATE
#define PACE_INDETERMINATE

#include "Incremental.hpp"
#include "Renderable.hpp"
#include "Temporal.hpp"

namespace pace {
  namespace details {
    namespace behaviors {
      template<typename Base, typename Derived>
      class Indeterminate : public Base {
        template<typename, typename>
        friend class Renderable;
        template<typename, typename>
        friend class Incremental;

        PACE__FORCEINLINE void prologue( io::CharPipeline& pipeline,
                                         std::uint32_t frame_cnt,
                                         bool style_off ) &
        {
          this->recent_tasks_ = this->task_cnt_.load( std::memory_order_relaxed );
          this->recent_point_ = std::chrono::steady_clock::now();
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->recent_tasks_,
                                                  0,
                                                  this->zero_point_,
                                                  this->recent_point_,
                                                  this->recent_point_,
                                                  frame_cnt,
                                                  style_off ) );
        }
        PACE__FORCEINLINE void monologue( io::CharPipeline& pipeline,
                                          std::uint32_t frame_cnt,
                                          bool style_off ) &
        {
          const auto recent_completed =
            utils::exchange( this->recent_tasks_, this->task_cnt_.load( std::memory_order_relaxed ) );
          const auto recent_time = utils::exchange( this->recent_point_, std::chrono::steady_clock::now() );
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->recent_tasks_,
                                                  recent_completed,
                                                  this->zero_point_,
                                                  recent_time,
                                                  this->recent_point_,
                                                  frame_cnt,
                                                  style_off ) );
        }
        PACE__FORCEINLINE void epilogue( io::CharPipeline& pipeline,
                                         std::uint32_t frame_cnt,
                                         bool style_off ) &
        {
          PACE__ASSERT( this->task_cnt_ <= this->task_end_ );
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->task_cnt_.load( std::memory_order_relaxed ),
                                                  this->recent_tasks_,
                                                  this->zero_point_,
                                                  this->recent_point_,
                                                  std::chrono::steady_clock::now(),
                                                  frame_cnt,
                                                  style_off ) );
        }

        void on_awaken()
        {
          this->task_end_ = this->config_.quota();
          this->task_cnt_.store( 0, std::memory_order_relaxed );
          this->zero_point_ = std::chrono::steady_clock::now();
        }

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

    // The type Renderable must be the top base class.
    PACE__INHERIT_REGISTER( behaviors::Indeterminate,
                            behaviors::Incremental,
                            behaviors::Temporal,
                            behaviors::Renderable );
  } // namespace details
} // namespace pace

#endif
