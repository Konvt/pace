#ifndef PACE_CUMULATIVE
#define PACE_CUMULATIVE

#include "Quantitative.hpp"
#include "Renderable.hpp"
#include "Temporal.hpp"

namespace pace {
  namespace details {
    namespace behaviors {
      template<typename Base, typename Derived>
      class Cumulative : public Base {
        template<typename, typename>
        friend class Renderable;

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

        void on_awaken() noexcept
        {
          this->task_cnt_.store( 0, std::memory_order_relaxed );
          this->task_end_   = static_cast<Derived*>( this )->config().quota();
          this->zero_point_ = std::chrono::steady_clock::now();
        }

      protected:
        Cumulative()                            = default;
        Cumulative( Cumulative&& )              = default;
        Cumulative& operator=( Cumulative&& ) & = default;
        ~Cumulative()                           = default;

      public:
        using Base::Base;
      };
    } // namespace behaviors

    // The type Renderable must be the top base class.
    PACE__INHERIT_REGISTER( behaviors::Cumulative,
                            behaviors::Temporal,
                            behaviors::Quantitative,
                            behaviors::Renderable );
  } // namespace details
} // namespace pace

#endif
