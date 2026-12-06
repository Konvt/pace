#ifndef PACE_AUTOMATION
#define PACE_AUTOMATION

#include "Indicator.hpp"
#include "details/behaviors/Completion.hpp"
#include "details/behaviors/Iterable.hpp"
#include "prefab/BasicBar.hpp"
#include <memory>
#include <type_traits>

namespace pace {
  namespace details {
    namespace wrappers {
      template<typename UI>
      class UIView {
        static_assert( std::is_base_of<Indicator, UI>::value, "the object must be an Indicator" );

      protected:
        UI& ui_;

        constexpr UIView( UI& ui ) noexcept : ui_ { ui } {}

      public:
        ~UIView() noexcept { ui_.abort(); }

        UI& operator*() noexcept { return ui_; };
        const UI& operator*() const noexcept { return ui_; }

        UI* operator->() noexcept { return std::addressof( ui_ ); }
        const UI* operator->() const noexcept { return std::addressof( ui_ ); }

        operator UI&() noexcept { return ui_; }
        operator const UI&() const noexcept { return ui_; }
      };
      template<typename UI>
      class UIBox {
        static_assert( !std::is_reference<UI>::value, "not an owner type" );
        static_assert( std::is_base_of<Indicator, UI>::value, "the object must be an Indicator" );

      protected:
        UI ui_;

        template<typename... Args>
        constexpr UIBox( Args&&... args ) noexcept( std::is_nothrow_constructible<UI, Args...>::value )
          : ui_ { std::forward<Args>( args )... }
        {}

        UIBox( UIBox&& )            = default;
        UIBox& operator=( UIBox&& ) = default;

        void swap( UIBox& other ) noexcept
        {
          using std::swap;
          swap( ui_, other.ui_ );
        }

      public:
        UI& operator*() & noexcept { return ui_; };
        const UI& operator*() const& noexcept { return ui_; }
        UI&& operator*() && noexcept { return std::move( ui_ ); };

        UI* operator->() noexcept { return std::addressof( ui_ ); }
        const UI* operator->() const noexcept { return std::addressof( ui_ ); }

        explicit operator UI&() & noexcept { return ui_; }
        explicit operator const UI&() const& noexcept { return ui_; }
      };

      template<typename Fn>
      class EventualRoutine {
        PACE__NO_UNIQUE_ADDR Fn hook_;

      protected:
        template<typename F>
        constexpr EventualRoutine( F&& hook ) noexcept( std::is_nothrow_constructible<Fn, F>::value )
          : hook_ { std::forward<F>( hook ) }
        {}

        void swap( EventualRoutine& other ) noexcept
        {
          using std::swap;
          swap( hook_, other.hook_ );
        }

      public:
        template<typename F, typename UI>
        static auto occur( F&& fn, UI& ui ) -> typename std::enable_if<
          traits::AllOf<traits::is_invocable<F&, UI&>, traits::Not<traits::is_invocable<F&&>>>::value>::type
        { (void)utils::invoke( std::forward<F>( fn ), ui ); }
        template<typename F, typename UI>
        static auto occur( F&& fn, UI& ) -> typename std::enable_if<
          traits::AllOf<traits::Not<traits::is_invocable<F&, UI&>>, traits::is_invocable<F&&>>::value>::type
        { (void)( std::forward<F>( fn )() ); }

        Fn& routine() & noexcept { return hook_; }
        const Fn& routine() const& noexcept { return hook_; }
        Fn&& routine() && noexcept { return std::move( hook_ ); }
      };
    } // namespace wrappers

    namespace traits {
      template<typename Fn, typename UI>
      using is_routine = AnyOf<is_invocable<Fn&>, is_invocable<Fn&, UI&>>;
    }
  } // namespace details

  namespace views {
    template<typename UI>
    class AutoFinish
      : public details::wrappers::UIView<UI>
      , public details::behaviors::Completion<AutoFinish<UI>>
      , public details::behaviors::UIterable<AutoFinish<UI>> {
    public:
      constexpr AutoFinish( UI& ui ) noexcept : details::wrappers::UIView<UI>( ui ) {}

      // We do not guarantee that the current type is definitely movable,
      // so please do not rely on this feature.
#if !PACE__CXX17
      AutoFinish( AutoFinish&& ) = default;
#endif

      // Given that C++ lacks a lifecycle mechanism,
      // we can only require reference types to maintain the affine property.
      AutoFinish( const AutoFinish& )            = delete;
      AutoFinish& operator=( const AutoFinish& ) = delete;
    };

    //////////////////////////////////////////////////

    template<typename UI, typename Fn>
    class AutoFinishWith
      : public details::wrappers::UIView<UI>
      , public details::wrappers::EventualRoutine<Fn>
      , public details::behaviors::CompletionWith<AutoFinishWith<UI, Fn>>
      , public details::behaviors::LIterable<AutoFinishWith<UI, Fn>> {
    public:
      template<typename F>
      constexpr AutoFinishWith( UI& ui, F&& hook ) noexcept( std::is_nothrow_constructible<Fn, F>::value )
        : details::wrappers::UIView<UI>( ui )
        , details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) )
      {}

#if !PACE__CXX17
      AutoFinishWith( AutoFinishWith&& ) = default;
#endif

      AutoFinishWith( const AutoFinishWith& )            = delete;
      AutoFinishWith& operator=( const AutoFinishWith& ) = delete;
    };

    //////////////////////////////////////////////////

    template<typename UI>
    class AutoRetire
      : public details::wrappers::UIView<UI>
      , public details::behaviors::Retirement<AutoRetire<UI>>
      , public details::behaviors::UIterable<AutoRetire<UI>> {
    public:
      constexpr AutoRetire( UI& ui ) noexcept : details::wrappers::UIView<UI>( ui ) {}

#if !PACE__CXX17
      AutoRetire( AutoRetire&& ) = default;
#endif

      AutoRetire( const AutoRetire& )            = delete;
      AutoRetire& operator=( const AutoRetire& ) = delete;
    };

    //////////////////////////////////////////////////

    template<typename UI, typename Fn>
    class AutoRetireWith
      : public details::wrappers::UIView<UI>
      , public details::wrappers::EventualRoutine<Fn>
      , public details::behaviors::RetirementWith<AutoRetireWith<UI, Fn>>
      , public details::behaviors::LIterable<AutoFinishWith<UI, Fn>> {
    public:
      template<typename F>
      constexpr AutoRetireWith( UI& ui, F&& hook ) noexcept( std::is_nothrow_constructible<Fn, F>::value )
        : details::wrappers::UIView<UI>( ui )
        , details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) )
      {}

#if !PACE__CXX17
      AutoRetireWith( AutoRetireWith&& ) = default;
#endif

      AutoRetireWith( const AutoRetireWith& )            = delete;
      AutoRetireWith& operator=( const AutoRetireWith& ) = delete;
    };

    //////////////////////////////////////////////////

    template<typename UI>
    AutoFinish<UI> auto_finish( UI& ui ) noexcept
    { return { ui }; }
    template<typename UI, typename F>
    // accept lvalue callback
    AutoFinishWith<UI, F> auto_finish( UI& ui, F&& callback )
    {
      static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                     "unknown callback type" );
      return { ui, std::forward<F>( callback ) };
    }

    //////////////////////////////////////////////////

    template<typename UI>
    AutoRetire<UI> auto_retire( UI& ui ) noexcept
    { return { ui }; }
    template<typename UI, typename F>
    AutoRetireWith<UI, F> auto_retire( UI& ui, F&& callback )
    {
      static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                     "unknown callback type" );
      return { ui, std::forward<F>( callback ) };
    }
  } // namespace views

  template<typename UI>
  class AutoFinish
    : public details::wrappers::UIBox<UI>
    , public details::behaviors::Completion<AutoFinish<UI>>
    , public details::behaviors::LIterable<AutoFinish<UI>> {
    using Box = details::wrappers::UIBox<UI>;

  public:
    /// @param args It can be many option arguments, a config object or even a bar object.
    template<typename... Args>
    constexpr AutoFinish( Args&&... args ) noexcept( std::is_nothrow_constructible<UI, Args...>::value )
#ifdef __cpp_concepts
      requires std::is_constructible_v<UI, Args...>
#endif
      : Box( std::forward<Args>( args )... )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Args...>::value, "invalid arguments" );
#endif
    }

    AutoFinish( AutoFinish&& )              = default;
    AutoFinish& operator=( AutoFinish&& ) & = default;

    using Box::swap;
    friend void swap( AutoFinish& a, AutoFinish& b ) noexcept { a.swap( b ); }

    operator views::AutoFinish<UI>() & noexcept { return { **this }; }
  };
  // Prepared for the parameters returned by DynamicBar::insert.
  template<typename UI>
  class AutoFinish<std::unique_ptr<UI>>
    : public details::behaviors::Completion<AutoFinish<std::unique_ptr<UI>>>
    , public details::behaviors::LIterable<AutoFinish<std::unique_ptr<UI>>> {
    std::unique_ptr<UI> ui_;

  public:
    PACE__CXX23_CNSTXPR AutoFinish( std::unique_ptr<UI>&& ui ) noexcept : ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    AutoFinish( AutoFinish&& )              = default;
    AutoFinish& operator=( AutoFinish&& ) & = default;

    std::unique_ptr<UI>& resource() & noexcept { return ui_; }
    const std::unique_ptr<UI>& resource() const& noexcept { return ui_; }
    std::unique_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    void swap( AutoFinish& other ) noexcept { ui_.swap( other.ui_ ); }
    friend void swap( AutoFinish& a, AutoFinish& b ) noexcept { a.swap( b ); }

    operator views::AutoFinish<UI>() & noexcept { return { **this }; }
  };
  template<typename UI>
  class AutoFinish<std::shared_ptr<UI>>
    : public details::behaviors::Completion<AutoFinish<std::shared_ptr<UI>>>
    , public details::behaviors::LIterable<AutoFinish<std::shared_ptr<UI>>> {
    std::shared_ptr<UI> ui_;

  public:
    PACE__CXX23_CNSTXPR AutoFinish( std::shared_ptr<UI> ui ) noexcept : ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    AutoFinish( const AutoFinish& )              = default;
    AutoFinish& operator=( const AutoFinish& ) & = default;
    AutoFinish( AutoFinish&& )                   = default;
    AutoFinish& operator=( AutoFinish&& ) &      = default;

    std::shared_ptr<UI>& resource() & noexcept { return ui_; }
    const std::shared_ptr<UI>& resource() const& noexcept { return ui_; }
    std::shared_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    void swap( AutoFinish& other ) noexcept { ui_.swap( other.ui_ ); }
    friend void swap( AutoFinish& a, AutoFinish& b ) noexcept { a.swap( b ); }

    operator views::AutoFinish<UI>() & noexcept { return { **this }; }
  };

#ifdef __cpp_deduction_guides
  template<typename UI>
  AutoFinish( std::unique_ptr<UI>&& ) -> AutoFinish<std::unique_ptr<UI>>;
  template<typename UI>
  AutoFinish( std::shared_ptr<UI>&& ) -> AutoFinish<std::shared_ptr<UI>>;
#endif

  //////////////////////////////////////////////////

  template<typename UI, typename Fn>
  class AutoFinishWith
    : public details::wrappers::UIBox<UI>
    , public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::CompletionWith<AutoFinishWith<UI, Fn>>
    , public details::behaviors::LIterable<AutoFinishWith<UI, Fn>> {
    using Box     = details::wrappers::UIBox<UI>;
    using Routine = details::wrappers::EventualRoutine<Fn>;

  public:
    /// @param obj The bar object or the config object.
    template<typename Obj, typename F
#ifdef __cpp_concepts
             >
      requires std::is_constructible_v<UI, Obj> && details::traits::is_routine<std::decay_t<F>, UI>::value
#else
             ,
             typename = typename std::enable_if<
               details::traits::is_routine<typename std::decay<F>::type, UI>::value>::type>
#endif
    constexpr AutoFinishWith( Obj&& obj, F&& hook )
      noexcept( std::is_nothrow_constructible<UI, Obj>::value && std::is_nothrow_constructible<Fn, F>::value )
      : Box( std::forward<Obj>( obj ) ), Routine( std::forward<F>( hook ) )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Obj>::value, "invalid arguments" );
#endif
    }

    /// @param options The option arguments.
    template<typename F, typename... Options
#ifdef __cpp_concepts
             >
      requires std::is_constructible_v<UI, Options...>
              && details::traits::is_routine<std::decay_t<F>, UI>::value
#else
             ,
             typename = typename std::enable_if<
               details::traits::is_routine<typename std::decay<F>::type, UI>::value>::type>
#endif
    constexpr AutoFinishWith( F&& hook, Options&&... options )
      noexcept( std::is_nothrow_constructible<UI, Options...>::value
                && std::is_nothrow_constructible<Fn, F>::value )
      : Box( std::forward<Options>( options )... ), Routine( std::forward<F>( hook ) )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Options...>::value, "invalid arguments" );
#endif
    }

    AutoFinishWith( AutoFinishWith&& )              = default;
    AutoFinishWith& operator=( AutoFinishWith&& ) & = default;

    void swap( AutoFinishWith& other ) noexcept
    {
      this->Routine::swap( other );
      this->Box::swap( other );
    }
    friend void swap( AutoFinishWith& a, AutoFinishWith& b ) noexcept { a.swap( b ); }

    operator views::AutoFinishWith<UI, Fn&>() & noexcept { return { **this, this->hook_ }; }
  };
  template<typename UI, typename Fn>
  class AutoFinishWith<std::unique_ptr<UI>, Fn>
    : public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::CompletionWith<AutoFinishWith<std::unique_ptr<UI>, Fn>>
    , public details::behaviors::LIterable<AutoFinishWith<std::unique_ptr<UI>, Fn>> {
    std::unique_ptr<UI> ui_;

  public:
    template<typename F>
    PACE__CXX23_CNSTXPR AutoFinishWith( std::unique_ptr<UI>&& ui, F&& hook )
      noexcept( std::is_nothrow_constructible<Fn, F>::value )
      : details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) ), ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    AutoFinishWith( AutoFinishWith&& )              = default;
    AutoFinishWith& operator=( AutoFinishWith&& ) & = default;

    std::unique_ptr<UI>& resource() & noexcept { return ui_; }
    const std::unique_ptr<UI>& resource() const& noexcept { return ui_; }
    std::unique_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoFinishWith& other ) noexcept
    {
      this->Routine::swap( other );
      ui_.swap( other.ui_ );
    }
    friend void swap( AutoFinishWith& a, AutoFinishWith& b ) noexcept { a.swap( b ); }

    operator views::AutoFinishWith<UI, Fn&>() & noexcept { return { *ui_, this->hook_ }; }
  };
  template<typename UI, typename Fn>
  class AutoFinishWith<std::shared_ptr<UI>, Fn>
    : public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::CompletionWith<AutoFinishWith<std::shared_ptr<UI>, Fn>>
    , public details::behaviors::LIterable<AutoFinishWith<std::shared_ptr<UI>, Fn>> {
    std::shared_ptr<UI> ui_;

  public:
    template<typename F>
    PACE__CXX23_CNSTXPR AutoFinishWith( std::shared_ptr<UI> ui, F&& hook )
      noexcept( std::is_nothrow_constructible<Fn, F>::value )
      : details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) ), ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    AutoFinishWith( const AutoFinishWith& )            = delete;
    AutoFinishWith& operator=( const AutoFinishWith& ) = delete;
    AutoFinishWith( AutoFinishWith&& )                 = default;
    AutoFinishWith& operator=( AutoFinishWith&& ) &    = default;

    std::shared_ptr<UI>& resource() & noexcept { return ui_; }
    const std::shared_ptr<UI>& resource() const& noexcept { return ui_; }
    std::shared_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoFinishWith& other ) noexcept
    {
      this->Routine::swap( other );
      ui_.swap( other.ui_ );
    }
    friend void swap( AutoFinishWith& a, AutoFinishWith& b ) noexcept { a.swap( b ); }

    operator views::AutoFinishWith<UI, Fn&>() & noexcept { return { *ui_, this->hook_ }; }
  };

#ifdef __cpp_deduction_guides
  template<typename UI, typename F>
  AutoFinishWith( std::unique_ptr<UI>&&, F&& ) -> AutoFinishWith<std::unique_ptr<UI>, std::decay_t<F>>;
  template<typename UI, typename F>
  AutoFinishWith( std::shared_ptr<UI>&&, F&& ) -> AutoFinishWith<std::shared_ptr<UI>, std::decay_t<F>>;
#endif

  //////////////////////////////////////////////////

  template<typename UI>
  class AutoRetire
    : public details::wrappers::UIBox<UI>
    , public details::behaviors::Retirement<AutoRetire<UI>>
    , public details::behaviors::LIterable<AutoRetire<UI>> {
    using Box = details::wrappers::UIBox<UI>;

  public:
    /// @param args It can be many option arguments, a config object or even a bar object.
    template<typename... Args>
    constexpr AutoRetire( Args&&... args ) noexcept( std::is_nothrow_constructible<UI, Args...>::value )
#ifdef __cpp_concepts
      requires std::is_constructible_v<UI, Args...>
#endif
      : Box( std::forward<Args>( args )... )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Args...>::value, "invalid arguments" );
#endif
    }

    AutoRetire( AutoRetire&& )              = default;
    AutoRetire& operator=( AutoRetire&& ) & = default;

    using Box::swap;
    friend void swap( AutoRetire& a, AutoRetire& b ) noexcept { a.swap( b ); }

    operator views::AutoRetire<UI>() & noexcept { return { **this }; }
  };
  template<typename UI>
  class AutoRetire<std::unique_ptr<UI>>
    : public details::behaviors::Retirement<AutoRetire<std::unique_ptr<UI>>>
    , public details::behaviors::LIterable<AutoRetire<std::unique_ptr<UI>>> {
    std::unique_ptr<UI> ui_;

  public:
    PACE__CXX23_CNSTXPR AutoRetire( std::unique_ptr<UI>&& ui ) noexcept : ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    AutoRetire( AutoRetire&& )              = default;
    AutoRetire& operator=( AutoRetire&& ) & = default;

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    std::unique_ptr<UI>& resource() & noexcept { return ui_; }
    const std::unique_ptr<UI>& resource() const& noexcept { return ui_; }
    std::unique_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoRetire& other ) noexcept { ui_.swap( other.ui_ ); }
    friend void swap( AutoRetire& a, AutoRetire& b ) noexcept { a.swap( b ); }

    operator views::AutoRetire<UI>() & noexcept { return { **this }; }
  };
  template<typename UI>
  class AutoRetire<std::shared_ptr<UI>>
    : public details::behaviors::Retirement<AutoRetire<std::shared_ptr<UI>>>
    , public details::behaviors::LIterable<AutoRetire<std::shared_ptr<UI>>> {
    std::shared_ptr<UI> ui_;

  public:
    PACE__CXX23_CNSTXPR AutoRetire( std::shared_ptr<UI> ui ) noexcept : ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    AutoRetire( const AutoRetire& )              = default;
    AutoRetire& operator=( const AutoRetire& ) & = default;
    AutoRetire( AutoRetire&& )                   = default;
    AutoRetire& operator=( AutoRetire&& ) &      = default;

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    std::shared_ptr<UI>& resource() & noexcept { return ui_; }
    const std::shared_ptr<UI>& resource() const& noexcept { return ui_; }
    std::shared_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoRetire& other ) noexcept { ui_.swap( other.ui_ ); }
    friend void swap( AutoRetire& a, AutoRetire& b ) noexcept { a.swap( b ); }

    operator views::AutoRetire<UI>() & noexcept { return { **this }; }
  };

#ifdef __cpp_deduction_guides
  template<typename UI>
  AutoRetire( std::unique_ptr<UI>&& ) -> AutoRetire<std::unique_ptr<UI>>;
  template<typename UI>
  AutoRetire( std::shared_ptr<UI>&& ) -> AutoRetire<std::shared_ptr<UI>>;
#endif

  //////////////////////////////////////////////////

  template<typename UI, typename Fn>
  class AutoRetireWith
    : public details::wrappers::UIBox<UI>
    , public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::RetirementWith<AutoRetireWith<UI, Fn>>
    , public details::behaviors::LIterable<AutoRetireWith<UI, Fn>> {
    using Box     = details::wrappers::UIBox<UI>;
    using Routine = details::wrappers::EventualRoutine<Fn>;

  public:
    /// @param obj The bar object or the config object.
    template<typename Obj, typename F
#ifdef __cpp_concepts
             >
      requires std::is_constructible_v<UI, Obj> && details::traits::is_routine<std::decay_t<F>, UI>::value
#else
             ,
             typename = typename std::enable_if<
               details::traits::is_routine<typename std::decay<F>::type, UI>::value>::type>
#endif
    constexpr AutoRetireWith( Obj&& obj, F&& hook )
      noexcept( std::is_nothrow_constructible<UI, Obj>::value && std::is_nothrow_constructible<Fn, F>::value )
      : Box( std::forward<Obj>( obj ) ), Routine( std::forward<F>( hook ) )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Obj>::value, "invalid arguments" );
#endif
    }

    /// @param options The option arguments.
    template<typename F, typename... Options
#ifdef __cpp_concepts
             >
      requires std::is_constructible_v<UI, Options...>
              && details::traits::is_routine<std::decay_t<F>, UI>::value
#else
             ,
             typename = typename std::enable_if<
               details::traits::is_routine<typename std::decay<F>::type, UI>::value>::type>
#endif
    constexpr AutoRetireWith( F&& hook, Options&&... options )
      noexcept( std::is_nothrow_constructible<UI, Options...>::value
                && std::is_nothrow_constructible<Fn, F>::value )
      : Box( std::forward<Options>( options )... ), Routine( std::forward<F>( hook ) )
    {
#ifndef __cpp_concepts
      static_assert( std::is_constructible<UI, Options...>::value, "invalid arguments" );
#endif
    }

    AutoRetireWith( AutoRetireWith&& )              = default;
    AutoRetireWith& operator=( AutoRetireWith&& ) & = default;

    void swap( AutoRetireWith& other ) noexcept
    {
      this->Routine::swap( other );
      this->Box::swap( other );
    }
    friend void swap( AutoRetireWith& a, AutoRetireWith& b ) noexcept { a.swap( b ); }

    operator views::AutoRetireWith<UI, Fn&>() & noexcept { return { **this, this->hook_ }; }
  };
  template<typename UI, typename Fn>
  class AutoRetireWith<std::unique_ptr<UI>, Fn>
    : public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::RetirementWith<AutoRetireWith<std::unique_ptr<UI>, Fn>>
    , public details::behaviors::LIterable<AutoRetireWith<std::unique_ptr<UI>, Fn>> {
    std::unique_ptr<UI> ui_;

  public:
    template<typename F>
    PACE__CXX23_CNSTXPR AutoRetireWith( std::unique_ptr<UI>&& ui, F&& hook )
      noexcept( std::is_nothrow_constructible<Fn, F>::value )
      : details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) ), ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    AutoRetireWith( AutoRetireWith&& )              = default;
    AutoRetireWith& operator=( AutoRetireWith&& ) & = default;

    std::unique_ptr<UI>& resource() & noexcept { return ui_; }
    const std::unique_ptr<UI>& resource() const& noexcept { return ui_; }
    std::unique_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoRetireWith& other ) noexcept
    {
      this->Routine::swap( other );
      ui_.swap( other.ui_ );
    }
    friend void swap( AutoRetireWith& a, AutoRetireWith& b ) noexcept { a.swap( b ); }

    operator views::AutoRetireWith<UI, Fn&>() & noexcept { return { *ui_, this->hook_ }; }
  };
  template<typename UI, typename Fn>
  class AutoRetireWith<std::shared_ptr<UI>, Fn>
    : public details::wrappers::EventualRoutine<Fn>
    , public details::behaviors::RetirementWith<AutoRetireWith<std::shared_ptr<UI>, Fn>>
    , public details::behaviors::LIterable<AutoRetireWith<std::shared_ptr<UI>, Fn>> {
    std::shared_ptr<UI> ui_;

  public:
    template<typename F>
    PACE__CXX23_CNSTXPR AutoRetireWith( std::shared_ptr<UI> ui, F&& hook )
      noexcept( std::is_nothrow_constructible<Fn, F>::value )
      : details::wrappers::EventualRoutine<Fn>( std::forward<F>( hook ) ), ui_ { std::move( ui ) }
    { PACE__ASSERT( ui_ != nullptr ); }

    UI& operator*() & noexcept { return *ui_; };
    const UI& operator*() const& noexcept { return *ui_; }
    UI&& operator*() && noexcept { return std::move( *ui_ ); };

    UI* operator->() noexcept { return ui_.get(); }
    const UI* operator->() const noexcept { return ui_.get(); }

    AutoRetireWith( const AutoRetireWith& )            = delete;
    AutoRetireWith& operator=( const AutoRetireWith& ) = delete;
    AutoRetireWith( AutoRetireWith&& )                 = default;
    AutoRetireWith& operator=( AutoRetireWith&& ) &    = default;

    std::shared_ptr<UI>& resource() & noexcept { return ui_; }
    const std::shared_ptr<UI>& resource() const& noexcept { return ui_; }
    std::shared_ptr<UI>&& resource() && noexcept { return std::move( ui_ ); }

    void swap( AutoRetireWith& other ) noexcept
    {
      this->Routine::swap( other );
      ui_.swap( other.ui_ );
    }
    friend void swap( AutoRetireWith& a, AutoRetireWith& b ) noexcept { a.swap( b ); }

    operator views::AutoRetireWith<UI, Fn&>() & noexcept { return { *ui_, this->hook_ }; }
  };

#ifdef __cpp_deduction_guides
  template<typename UI, typename F>
  AutoRetireWith( std::unique_ptr<UI>&&, F&& ) -> AutoRetireWith<std::unique_ptr<UI>, std::decay_t<F>>;
  template<typename UI, typename F>
  AutoRetireWith( std::shared_ptr<UI>&&, F&& ) -> AutoRetireWith<std::shared_ptr<UI>, std::decay_t<F>>;
#endif

  //////////////////////////////////////////////////

  /// @param args It can be many option arguments, a config object or even a bar object.
  template<typename Bar, typename... Args>
  PACE__NODISCARD PACE__FORCEINLINE constexpr auto auto_finish( Args&&... args ) ->
#ifdef __cpp_concepts
    AutoFinish<Bar>
    requires std::is_base_of_v<Indicator, Bar> && std::is_constructible_v<Bar, Args...>
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_base_of<Indicator, Bar>, std::is_constructible<Bar, Args...>>::value,
      AutoFinish<Bar>>::type
#endif
  { return { std::forward<Args>( args )... }; }
  template<typename UI>
  PACE__NODISCARD PACE__FORCEINLINE constexpr auto auto_finish( std::unique_ptr<UI>&& ui )
    -> AutoFinish<std::unique_ptr<UI>>
  { return { std::move( ui ) }; }
  template<typename UI>
  PACE__NODISCARD PACE__FORCEINLINE constexpr auto auto_finish( std::shared_ptr<UI> ui )
    -> AutoFinish<std::shared_ptr<UI>>
  { return { std::move( ui ) }; }

  /// @param obj The bar object or the config object.
  template<typename Bar, typename Obj, typename F>
  PACE__NODISCARD constexpr auto auto_finish( Obj&& obj, F&& callback ) ->
#ifdef __cpp_concepts
    AutoFinishWith<Bar, std::decay_t<F>>
    requires std::is_base_of_v<Indicator, Bar> && details::traits::is_routine<std::decay_t<F>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_base_of<Indicator, Bar>,
                             details::traits::is_routine<typename std::decay<F>::type, Bar>>::value,
      AutoFinishWith<Bar, typename std::decay<F>::type>>::type
#endif
  { return { std::forward<Obj>( obj ), std::forward<F>( callback ) }; }
  /// @param options The option arguments.
  template<typename Bar, typename F, typename... Options>
  PACE__NODISCARD constexpr auto auto_finish( F&& callback, Options&&... options ) ->
#ifdef __cpp_concepts
    AutoFinishWith<Bar, std::decay_t<F>>
    requires std::is_base_of_v<Indicator, Bar> && details::traits::is_routine<std::decay_t<F>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_base_of<Indicator, Bar>,
                             details::traits::is_routine<typename std::decay<F>::type, Bar>>::value,
      AutoFinishWith<Bar, typename std::decay<F>::type>>::type
#endif
  { return { std::forward<F>( callback ), std::forward<Options>( options )... }; }
  template<typename UI, typename F>
  PACE__NODISCARD constexpr auto auto_finish( std::unique_ptr<UI>&& ui, F&& callback )
    -> AutoFinishWith<std::unique_ptr<UI>, typename std::decay<F>::type>
  {
    static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                   "unknown callback type" );
    return { std::move( ui ), std::forward<F>( callback ) };
  }
  template<typename UI, typename F>
  PACE__NODISCARD constexpr auto auto_finish( std::shared_ptr<UI> ui, F&& callback )
    -> AutoFinishWith<std::shared_ptr<UI>, typename std::decay<F>::type>
  {
    static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                   "unknown callback type" );
    return { std::move( ui ), std::forward<F>( callback ) };
  }

  /// @param args It can be many option arguments, a config object or even a bar object.
  template<typename Bar, typename... Args>
  PACE__NODISCARD PACE__FORCEINLINE constexpr auto auto_retire( Args&&... args ) ->
#ifdef __cpp_concepts
    AutoRetire<Bar>
    requires std::is_constructible_v<Bar, Args...>
#else
    typename std::enable_if<std::is_constructible<Bar, Args...>::value, AutoRetire<Bar>>::type
#endif
  { return { std::forward<Args>( args )... }; }
  template<typename Bar>
  PACE__NODISCARD constexpr auto auto_retire( std::unique_ptr<Bar>&& ui ) -> AutoRetire<std::unique_ptr<Bar>>
  { return { std::move( ui ) }; }
  template<typename Bar>
  PACE__NODISCARD constexpr auto auto_retire( std::shared_ptr<Bar> ui ) -> AutoRetire<std::shared_ptr<Bar>>
  { return { std::move( ui ) }; }

  /// @param obj The bar object or the config object.
  template<typename Bar, typename Obj, typename F>
  PACE__NODISCARD constexpr auto auto_retire( Obj&& obj, F&& callback ) ->
#ifdef __cpp_concepts
    AutoRetireWith<Bar, std::decay_t<F>>
    requires std::is_base_of_v<Indicator, Bar> && details::traits::is_routine<std::decay_t<F>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_base_of<Indicator, Bar>,
                             details::traits::is_routine<typename std::decay<F>::type, Bar>>::value,
      AutoRetireWith<Bar, typename std::decay<F>::type>>::type
#endif
  { return { std::forward<Obj>( obj ), std::forward<F>( callback ) }; }
  /// @param options The option arguments.
  template<typename Bar, typename F, typename... Options>
  PACE__NODISCARD constexpr auto auto_retire( F&& callback, Options&&... options ) ->
#ifdef __cpp_concepts
    AutoRetireWith<Bar, std::decay_t<F>>
    requires std::is_base_of_v<Indicator, Bar> && details::traits::is_routine<std::decay_t<F>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_base_of<Indicator, Bar>,
                             details::traits::is_routine<typename std::decay<F>::type, Bar>>::value,
      AutoRetireWith<Bar, typename std::decay<F>::type>>::type
#endif
  { return { std::forward<F>( callback ), std::forward<Options>( options )... }; }
  template<typename UI, typename F>
  PACE__NODISCARD constexpr auto auto_retire( std::unique_ptr<UI>&& ui, F&& callback )
    -> AutoRetireWith<std::unique_ptr<UI>, typename std::decay<F>::type>
  {
    static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                   "unknown callback type" );
    return { std::move( ui ), std::forward<F>( callback ) };
  }
  template<typename UI, typename F>
  PACE__NODISCARD constexpr auto auto_retire( std::shared_ptr<UI>&& ui, F&& callback )
    -> AutoRetireWith<std::shared_ptr<UI>, typename std::decay<F>::type>
  {
    static_assert( details::traits::is_routine<typename std::decay<F>::type, UI>::value,
                   "unknown callback type" );
    return { std::move( ui ), std::forward<F>( callback ) };
  }

  //////////////////////////////////////////////////

  template<Channel Sink = Channel::Err,
           Policy Mode  = Policy::Async,
           Region Zone  = Region::Fixed,
           typename Soul>
  PACE__NODISCARD auto auto_finish( Soul&& cfg ) ->
#ifdef __cpp_concepts
    AutoFinish<prefab::BasicBar<std::decay_t<Soul>, Sink, Mode, Zone>>
    requires details::traits::is_config<std::decay_t<Soul>>::value
#else
    typename std::enable_if<
      details::traits::is_config<typename std::decay<Soul>::type>::value,
      AutoFinish<prefab::BasicBar<typename std::decay<Soul>::type, Sink, Mode, Zone>>>::type
#endif
  { return { std::forward<Soul>( cfg ) }; }
  template<typename Soul, Channel Sink, Policy Mode, Region Zone>
  PACE__NODISCARD auto auto_finish( prefab::BasicBar<Soul, Sink, Mode, Zone>&& bar )
    -> AutoFinish<prefab::BasicBar<Soul, Sink, Mode, Zone>>
  { return { std::move( bar ) }; }
  template<typename Config,
           Channel Sink = Channel::Err,
           Policy Mode  = Policy::Async,
           Region Zone  = Region::Fixed,
           typename... Options>
  PACE__NODISCARD auto auto_finish( Options&&... options ) ->
#ifdef __cpp_concepts
    AutoFinish<prefab::BasicBar<Config, Sink, Mode, Zone>>
    requires details::traits::is_config<Config>::value && std::is_constructible_v<Config, Options...>
#else
    typename std::enable_if<details::traits::AllOf<details::traits::is_config<Config>,
                                                   std::is_constructible<Config, Options...>>::value,
                            AutoFinish<prefab::BasicBar<Config, Sink, Mode, Zone>>>::type
#endif
  { return { std::forward<Options>( options )... }; }

  //////////////////////////////////////////////////

  template<Channel Sink = Channel::Err,
           Policy Mode  = Policy::Async,
           Region Zone  = Region::Fixed,
           typename Soul,
           typename F,
           typename... Options>
  PACE__NODISCARD auto auto_finish( Soul&& cfg, F&& callback ) ->
#ifdef __cpp_concepts
    AutoFinishWith<prefab::BasicBar<std::decay_t<Soul>, Sink, Mode, Zone>, typename std::decay<F>::type>
    requires details::traits::is_config<std::decay_t<Soul>>::value
          && details::traits::is_routine<std::decay_t<F>,
                                         prefab::BasicBar<std::decay_t<Soul>, Sink, Mode, Zone>>::value
#else
    typename std::enable_if<
      details::traits::AllOf<details::traits::is_config<typename std::decay<Soul>::type>,
                             details::traits::is_routine<
                               typename std::decay<F>::type,
                               prefab::BasicBar<typename std::decay<Soul>::type, Sink, Mode, Zone>>>::value,
      AutoFinishWith<prefab::BasicBar<typename std::decay<Soul>::type, Sink, Mode, Zone>,
                     typename std::decay<F>::type>>::type
#endif
  {
#ifndef __cpp_concepts
    static_assert( details::traits::is_config<typename std::decay<Soul>::type>::value, "not a valid object" );
#endif
    return { std::forward<Soul>( cfg ), std::forward<F>( callback ) };
  }
  template<typename Soul, Channel Sink, Policy Mode, Region Zone, typename F, typename... Options>
  PACE__NODISCARD auto auto_finish( prefab::BasicBar<Soul, Sink, Mode, Zone>&& bar, F&& callback ) ->
#ifdef __cpp_concepts
    AutoFinishWith<prefab::BasicBar<Soul, Sink, Mode, Zone>, typename std::decay<F>::type>
    requires details::traits::is_routine<std::decay_t<F>, prefab::BasicBar<Soul, Sink, Mode, Zone>>::value
#else
    typename std::enable_if<
      details::traits::is_routine<typename std::decay<F>::type,
                                  prefab::BasicBar<Soul, Sink, Mode, Zone>>::value,
      AutoFinishWith<prefab::BasicBar<Soul, Sink, Mode, Zone>, typename std::decay<F>::type>>::type
#endif
  { return { std::move( bar ), std::forward<F>( callback ) }; }
  template<typename Config,
           Channel Sink = Channel::Err,
           Policy Mode  = Policy::Async,
           Region Zone  = Region::Fixed,
           typename F,
           typename... Options>
  PACE__NODISCARD auto auto_finish( F&& callback, Options&&... options ) ->
#ifdef __cpp_concepts
    AutoFinishWith<prefab::BasicBar<Config, Sink, Mode, Zone>, typename std::decay<F>::type>
    requires details::traits::is_config<Config>::value
          && details::traits::is_routine<typename std::decay<F>::type,
                                         prefab::BasicBar<Config, Sink, Mode, Zone>>::value
#else
    typename std::enable_if<
      details::traits::AllOf<details::traits::is_config<Config>,
                             details::traits::is_routine<typename std::decay<F>::type,
                                                         prefab::BasicBar<Config, Sink, Mode, Zone>>>::value,
      AutoFinishWith<prefab::BasicBar<Config, Sink, Mode, Zone>, typename std::decay<F>::type>>::type
#endif
  { return { std::forward<F>( callback ), std::forward<Options>( options )... }; }

  //////////////////////////////////////////////////

  template<typename Config,
           Channel Sink = Channel::Err,
           Policy Mode  = Policy::Async,
           Region Zone  = Region::Fixed,
           typename... Options>
  PACE__NODISCARD auto auto_retire( Options&&... options ) ->
#ifdef __cpp_concepts
    AutoRetire<prefab::BasicBar<Config, Sink, Mode, Zone>>
    requires details::traits::is_config<Config>::value && std::is_constructible_v<Config, Options...>
#else
    typename std::enable_if<details::traits::AllOf<details::traits::is_config<Config>,
                                                   std::is_constructible<Config, Options...>>::value,
                            AutoRetire<prefab::BasicBar<Config, Sink, Mode, Zone>>>::type
#endif
  { return { std::forward<Options>( options )... }; }

#ifdef __cpp_deduction_guides
  template<typename Soul, Channel Sink, Policy Mode, Region Zone>
  AutoFinish( prefab::BasicBar<Soul, Sink, Mode, Zone>&& )
    -> AutoFinish<prefab::BasicBar<Soul, Sink, Mode, Zone>>;

  template<typename Soul, Channel Sink, Policy Mode, Region Zone, typename F>
  AutoFinishWith( prefab::BasicBar<Soul, Sink, Mode, Zone>&&, F&& )
    -> AutoFinishWith<prefab::BasicBar<Soul, Sink, Mode, Zone>, std::decay_t<F>>;

  template<typename Soul, Channel Sink, Policy Mode, Region Zone>
  AutoRetire( prefab::BasicBar<Soul, Sink, Mode, Zone>&& )
    -> AutoRetire<prefab::BasicBar<Soul, Sink, Mode, Zone>>;
#endif

  /**
   * A `Config`-based overload of `iterate` would normally be expected here,
   * but we intentionally omit one for the following reasons:

   * `iterate` does not express the *construction* of a progress bar.
   * Instead, it uses the contents of the argument list to create a side-effect object
   * (i.e. a progress bar object) for visualizing range traversal,
   * and then immediately uses it.

   * In principle, unless its returned `TrackedSpan` is explicitly stored,
   * the generated side-effect object essentially satisfies the affine property
   * (i.e. it is used at most once).

   * Furthermore, since `BasicBar`'s constructor supports forwarding constructor arguments
   * of `Config` types, this does not affect the resulting user experience.

   * Additionally, providing such overloads would form a Cartesian product
   * between different completion strategies and different range specifications,
   * leading to combinatorial explosion.
   * This would significantly increase the burden on overload resolution
   * and consequently lengthen compile times, which is not worth the cost.

   * Moreover, the parameter list required by the `Config`-based version would simply be too long
   * compared to the concise `Bar`-based version.
   */

  //////////////////////////////////////////////////

  template<typename Bar, template<typename> class Automation = AutoFinish, typename N, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( N startpoint, N endpoint, N step, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>
    requires std::is_arithmetic_v<N> && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_arithmetic<N>, std::is_constructible<Bar, Options...>>::value,
      views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>>::type
#endif
  {
    return {
      { startpoint, endpoint, step },
      Automation<Bar>( std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( N startpoint,
                                                       N endpoint,
                                                       N step,
                                                       Act&& act,
                                                       Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, std::decay_t<Act>>>
    requires std::is_arithmetic_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_arithmetic<N>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return {
      { startpoint, endpoint, step },
      AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                           std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename N,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( N startpoint, N endpoint, N step, Proc&& op, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_arithmetic_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_arithmetic<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    Automation<Bar>( std::forward<Options>( options )... )
      .iterate( startpoint, endpoint, step, std::forward<Proc>( op ) );
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( N startpoint,
                                       N endpoint,
                                       N step,
                                       Proc&& op,
                                       Act&& act,
                                       Options&&... options )
#ifdef __cpp_concepts
    requires std::is_arithmetic_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_arithmetic<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( startpoint, endpoint, step, std::forward<Proc>( op ) );
  }

  //////////////////////////////////////////////////

  template<typename Bar, template<typename> class Automation = AutoFinish, typename N, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( N endpoint, N step, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>
    requires std::is_floating_point_v<N> && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_floating_point<N>, std::is_constructible<Bar, Options...>>::value,
      views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>>::type
#endif
  {
    return {
      { {}, endpoint, step },
      Automation<Bar>( std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( N endpoint, N step, Act&& act, Options&&... options )
    ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, std::decay_t<Act>>>
    requires std::is_floating_point_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_floating_point<N>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return {
      { {}, endpoint, step },
      AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                           std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename N,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( N endpoint, N step, Proc&& op, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_floating_point_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_floating_point<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    Automation<Bar>( std::forward<Options>( options )... )
      .iterate( endpoint, step, std::forward<Proc>( op ) );
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( N endpoint, N step, Proc&& op, Act&& act, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_floating_point_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_floating_point<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( endpoint, step, std::forward<Proc>( op ) );
  }

  //////////////////////////////////////////////////

  template<typename Bar, template<typename> class Automation = AutoFinish, typename N, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( N startpoint, N endpoint, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_integral<N>, std::is_constructible<Bar, Options...>>::value,
      views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>>::type
#endif
  {
    return {
      { startpoint, endpoint },
      Automation<Bar>( std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( N startpoint,
                                                       N endpoint,
                                                       Act&& act,
                                                       Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, std::decay_t<Act>>>
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_integral<N>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return {
      { startpoint, endpoint },
      AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                           std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename N,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( N startpoint, N endpoint, Proc&& op, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_integral<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    Automation<Bar>( std::forward<Options>( options )... )
      .iterate( startpoint, endpoint, std::forward<Proc>( op ) );
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( N startpoint, N endpoint, Proc&& op, Act&& act, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>

#else
    -> typename std::enable_if<
      details::traits::AllOf<std::is_integral<N>, std::is_constructible<Bar, Options...>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( startpoint, endpoint, std::forward<Proc>( op ) );
  }

  //////////////////////////////////////////////////

  template<typename Bar, template<typename> class Automation = AutoFinish, typename N, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( N endpoint, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_integral<N>, std::is_constructible<Bar, Options...>>::value,
      views::TrackedSpan<views::NumericSpan<N>, Automation<Bar>>>::type
#endif
  { return { { endpoint }, Automation<Bar>( std::forward<Options>( options )... ) }; }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( N endpoint, Act&& act, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, std::decay_t<Act>>>
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<std::is_integral<N>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::NumericSpan<N>, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return { { endpoint },
             AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                                  std::forward<Options>( options )... ) };
  }
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename N,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( N endpoint, Proc&& op, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_integral<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  { Automation<Bar>( std::forward<Options>( options )... ).iterate( endpoint, std::forward<Proc>( op ) ); }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename N,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( N endpoint, Proc&& op, Act&& act, Options&&... options )
#ifdef __cpp_concepts
    requires std::is_integral_v<N> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, N>::value
#else
    -> typename std::enable_if<details::traits::AllOf<std::is_integral<N>,
                                                      std::is_constructible<Bar, Options...>,
                                                      details::traits::is_invocable<Proc&, N>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( endpoint, std::forward<Proc>( op ) );
  }

  //////////////////////////////////////////////////

  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename Itr,
           typename Snt,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( Itr startpoint, Snt endpoint, Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<std::ranges::subrange<Itr, Snt, std::ranges::subrange_kind::sized>, Automation<Bar>>
    requires details::traits::is_sized_cursor<Itr, Snt>::value && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<details::traits::AllOf<details::traits::is_sized_cursor<Itr, Snt>,
                                                   std::is_constructible<Bar, Options...>>::value,
                            views::TrackedSpan<views::IteratorSpan<Itr, Snt>, Automation<Bar>>>::type
#endif
  {
    return {
      { std::move( startpoint ), std::move( endpoint ) },
      Automation<Bar>( std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename Itr,
           typename Snt,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( Itr startpoint,
                                                       Snt endpoint,
                                                       Act&& act,
                                                       Options&&... options ) ->
#ifdef __cpp_concepts
    views::TrackedSpan<std::ranges::subrange<Itr, Snt, std::ranges::subrange_kind::sized>,
                       AutomationWith<Bar, std::decay_t<Act>>>
    requires details::traits::is_sized_cursor<Itr, Snt>::value && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<details::traits::is_sized_cursor<Itr, Snt>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::IteratorSpan<Itr, Snt>,
                         AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return {
      { std::move( startpoint ), std::move( endpoint ) },
      AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                           std::forward<Options>( options )... )
    };
  }
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           typename Itr,
           typename Snt,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( Itr startpoint, Snt endpoint, Proc&& op, Options&&... options )
#ifdef __cpp_concepts
    requires details::traits::is_sized_cursor<Itr, Snt>::value && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, details::traits::IterReference_t<Itr>>::value
#else
    -> typename std::enable_if<details::traits::AllOf<
      details::traits::is_sized_cursor<Itr, Snt>,
      std::is_constructible<Bar, Options...>,
      details::traits::is_invocable<Proc&, details::traits::IterReference_t<Itr>>>::value>::type
#endif
  {
    Automation<Bar>( std::forward<Options>( options )... )
      .iterate( std::move( startpoint ), std::move( endpoint ), std::forward<Proc>( op ) );
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           typename Itr,
           typename Snt,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( Itr startpoint,
                                       Snt endpoint,
                                       Proc&& op,
                                       Act&& act,
                                       Options&&... options )
#ifdef __cpp_concepts
    requires details::traits::is_sized_cursor<Itr, Snt>::value && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&, details::traits::IterReference_t<Itr>>::value
#else
    -> typename std::enable_if<details::traits::AllOf<
      details::traits::is_sized_cursor<Itr, Snt>,
      std::is_constructible<Bar, Options...>,
      details::traits::is_invocable<Proc&, details::traits::IterReference_t<Itr>>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( std::move( startpoint ), std::move( endpoint ), std::forward<Proc>( op ) );
  }

  //////////////////////////////////////////////////

  template<typename Bar, template<typename> class Automation = AutoFinish, class R, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( R& range, Options&&... options ) ->
#ifdef __cpp_lib_concepts
    views::TrackedSpan<std::ranges::subrange<std::ranges::iterator_t<R>,
                                             std::ranges::sentinel_t<R>,
                                             std::ranges::subrange_kind::sized>,
                       Automation<Bar>>
    requires std::ranges::sized_range<R> && ( !std::ranges::view<R> )
          && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<details::traits::AllOf<details::traits::is_sized_range<R>,
                                                   std::is_constructible<Bar, Options...>>::value,
                            views::TrackedSpan<views::SizedSpan<R>, Automation<Bar>>>::type
#endif
  { return { { range }, Automation<Bar>( std::forward<Options>( options )... ) }; }
  template<typename Bar, template<typename> class Automation = AutoFinish, class R, typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( R&& range, Options&&... options ) ->
#ifdef __cpp_lib_concepts
    views::TrackedSpan<R, Automation<Bar>>
    requires std::ranges::sized_range<R> && ( !std::ranges::view<R> )
          && std::is_constructible_v<Bar, Options...>
#else
    typename std::enable_if<details::traits::AllOf<details::traits::is_sized_range<R>,
                                                   std::is_constructible<Bar, Options...>>::value,
                            views::TrackedSpan<R, Automation<Bar>>>::type
#endif
  { return { std::forward<R>( range ), Automation<Bar>( std::forward<Options>( options )... ) }; }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           class R,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( R& range, Act&& act, Options&&... options ) ->
#ifdef __cpp_lib_concepts
    views::TrackedSpan<std::ranges::subrange<std::ranges::iterator_t<R>,
                                             std::ranges::sentinel_t<R>,
                                             std::ranges::subrange_kind::sized>,
                       AutomationWith<Bar, std::decay_t<Act>>>
    requires std::ranges::sized_range<R> && ( !std::ranges::view<R> )
          && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<details::traits::is_sized_range<R>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<views::SizedSpan<R>, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return { { range },
             AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                                  std::forward<Options>( options )... ) };
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           class R,
           typename Act,
           typename... Options>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( R&& range, Act&& act, Options&&... options ) ->
#ifdef __cpp_lib_concepts
    views::TrackedSpan<R, AutomationWith<Bar, std::decay_t<Act>>>
    requires std::ranges::sized_range<R> && ( !std::ranges::view<R> )
          && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
#else
    typename std::enable_if<
      details::traits::AllOf<details::traits::is_sized_range<R>,
                             std::is_constructible<Bar, Options...>,
                             details::traits::is_routine<typename std::decay<Act>::type, Bar>>::value,
      views::TrackedSpan<R, AutomationWith<Bar, typename std::decay<Act>::type>>>::type
#endif
  {
    return { std::forward<R>( range ),
             AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                                  std::forward<Options>( options )... ) };
  }
#ifdef __cpp_lib_concepts
  template<typename Bar, template<typename> class Automation = AutoFinish, class R, typename... Options>
    requires std::ranges::sized_range<R> && std::ranges::view<R> && std::is_constructible_v<Bar, Options...>
  PACE__NODISCARD PACE__FORCEINLINE auto iterate( R view, Options&&... options )
    -> views::TrackedSpan<R, Automation<Bar>>
  { return { std::move( view ), Automation<Bar>( std::forward<Options>( options )... ) }; }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           class R,
           typename Act,
           typename... Options>
    requires std::ranges::sized_range<R> && std::ranges::view<R> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_routine<std::decay_t<Act>, Bar>::value
  PACE__NODISCARD PACE__FORCEINLINE auto iterate_with( R view, Act&& act, Options&&... options )
    -> views::TrackedSpan<R, AutomationWith<Bar, std::decay_t<Act>>>
  {
    return { std::move( view ),
             AutomationWith<Bar, std::decay_t<Act>>( std::forward<Act>( act ),
                                                     std::forward<Options>( options )... ) };
  }
#endif
  template<typename Bar,
           template<typename> class Automation = AutoFinish,
           class R,
           typename Proc,
           typename... Options>
  PACE__FORCEINLINE auto iterate( R&& range, Proc&& op, Options&&... options )
#ifdef __cpp_lib_concepts
    requires std::ranges::sized_range<std::remove_reference_t<R>> && std::is_constructible_v<Bar, Options...>
          && details::traits::is_invocable<Proc&,
                                           details::traits::IterReference_t<details::traits::IteratorOf_t<
                                             std::remove_reference_t<R>>>>::value
#else
    -> typename std::enable_if<details::traits::AllOf<
      details::traits::is_sized_range<typename std::remove_reference<R>::type>,
      std::is_constructible<Bar, Options...>,
      details::traits::is_invocable<Proc&,
                                    details::traits::IterReference_t<details::traits::IteratorOf_t<
                                      typename std::remove_reference<R>::type>>>>::value>::type
#endif
  {
    Automation<Bar>( std::forward<Options>( options )... )
      .iterate( std::forward<R>( range ), std::forward<Proc>( op ) );
  }
  template<typename Bar,
           template<typename, typename> class AutomationWith = AutoFinishWith,
           class R,
           typename Proc,
           typename Act,
           typename... Options>
  PACE__FORCEINLINE auto iterate_with( R&& range, Proc&& op, Act&& act, Options&&... options )
#ifdef __cpp_lib_concepts
    requires std::ranges::sized_range<std::remove_reference_t<R>> && std::is_constructible_v<Bar, Options...>
#else
    -> typename std::enable_if<
      details::traits::AllOf<details::traits::is_sized_range<typename std::remove_reference<R>::type>,
                             std::is_constructible<Bar, Options...>>::value>::type
#endif
  {
    static_assert( details::traits::is_routine<typename std::decay<Act>::type, Bar>::value,
                   "unknown callback type" );
    AutomationWith<Bar, typename std::decay<Act>::type>( std::forward<Act>( act ),
                                                         std::forward<Options>( options )... )
      .iterate( std::forward<R>( range ), std::forward<Proc>( op ) );
  }
} // namespace pace

#endif
