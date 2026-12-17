#ifndef PACE_PLAIN
#define PACE_PLAIN

#include "Incremental.hpp"
#include "Renderable.hpp"
#include "Temporal.hpp"

namespace pace {
  namespace details {
    namespace behaviors {
      template<typename Base, typename Derived>
      class Plain : public Base {
        template<typename, typename>
        friend class Renderable;

        PACE__FORCEINLINE void prologue( io::CharPipeline& pipeline, bool style_off ) &
        {
          PACE__ASSERT( this->task_cnt_ <= this->task_end_ );
          this->recent_count_ = this->task_cnt_.load( std::memory_order_relaxed );
          this->recent_point_ = std::chrono::steady_clock::now();
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->recent_count_,
                                                  0,
                                                  this->zero_point_,
                                                  this->recent_point_,
                                                  this->recent_point_,
                                                  style_off ) );
        }
        PACE__FORCEINLINE void monologue( io::CharPipeline& pipeline, bool style_off ) &
        {
          PACE__ASSERT( this->task_cnt_ <= this->task_end_ );
          const auto recent_completed =
            utils::exchange( this->recent_count_, this->task_cnt_.load( std::memory_order_relaxed ) );
          const auto recent_time = utils::exchange( this->recent_point_, std::chrono::steady_clock::now() );
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->recent_count_,
                                                  recent_completed,
                                                  this->zero_point_,
                                                  recent_time,
                                                  this->recent_point_,
                                                  style_off ) );
        }
        PACE__FORCEINLINE void epilogue( io::CharPipeline& pipeline, bool style_off ) &
        {
          PACE__ASSERT( this->task_cnt_ <= this->task_end_ );
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->task_cnt_.load( std::memory_order_relaxed ),
                                                  this->recent_count_,
                                                  this->zero_point_,
                                                  this->recent_point_,
                                                  std::chrono::steady_clock::now(),
                                                  style_off ) );
        }

      protected:
        Plain()                       = default;
        Plain( Plain&& )              = default;
        Plain& operator=( Plain&& ) & = default;
        ~Plain()                      = default;

      public:
        using Base::Base;
      };
    } // namespace behaviors

    // The type Renderable must be the top base class.
    PACE__INHERIT_REGISTER( behaviors::Plain,
                            behaviors::Incremental,
                            behaviors::Temporal,
                            behaviors::Renderable );
  } // namespace details
} // namespace pace

#endif
