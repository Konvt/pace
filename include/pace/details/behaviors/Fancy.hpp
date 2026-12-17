#ifndef PACE_FANCY
#define PACE_FANCY

#include "Motional.hpp"
#include "Plain.hpp"

namespace pace {
  namespace details {
    namespace behaviors {
      template<typename Base, typename Derived>
      class Fancy : public Base {
        template<typename, typename>
        friend class Renderable;

        PACE__FORCEINLINE void prologue( io::CharPipeline& pipeline, bool style_off ) &
        {
          PACE__ASSERT( this->task_cnt_ <= this->task_end_ );
          this->frame_cnt_    = 0;
          this->recent_count_ = this->task_cnt_.load( std::memory_order_relaxed );
          this->recent_point_ = std::chrono::steady_clock::now();
          this->config_.build( pipeline,
                               render::Parameter( this->task_end_,
                                                  this->recent_count_,
                                                  0,
                                                  this->zero_point_,
                                                  this->recent_point_,
                                                  this->recent_point_,
                                                  this->frame_cnt_,
                                                  style_off ) );
          ++this->frame_cnt_;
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
                                                  this->frame_cnt_,
                                                  style_off ) );
          ++this->frame_cnt_;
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
                                                  this->frame_cnt_,
                                                  style_off ) );
        }

      protected:
        Fancy()                       = default;
        Fancy( Fancy&& )              = default;
        Fancy& operator=( Fancy&& ) & = default;
        ~Fancy()                      = default;

      public:
        using Base::Base;
      };
    } // namespace behaviors

    // The Plain declaration is merely to resolve the uncertain dependency sequence,
    // and it has nothing to do with the dependency relationships among them.
    PACE__INHERIT_REGISTER( behaviors::Fancy, behaviors::Plain, behaviors::Motional );
  } // namespace details
} // namespace pace

#endif
