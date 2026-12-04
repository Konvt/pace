#ifndef PACE_PROVIDER
#define PACE_PROVIDER

#include "../details/core/Core.hpp"
#include <type_traits>

namespace pace {
  namespace config {
    // Provide default values for the specified config and option.
    template<typename Config, typename Option>
    struct Provider {
      static_assert( std::is_default_constructible<Option>::value,
                     "the provided parameters cannot be constructed by default" );
      static constexpr Option provide() noexcept( std::is_nothrow_default_constructible<Option>::value )
      { return {}; }
    };

#ifdef __cpp_variable_templates
    // Allows providing a lambda that returns a default values directly
    // instead of specializing the entire Provider.
    template<typename Config, typename Option>
    PACE__CXX17_INLINE constexpr auto& provider = Provider<Config, Option>::provide;
#endif

#define PACE__PROVIDE_FOR( Config, Option, Defaults )                                    \
  template<>                                                                             \
  struct pace::config::Provider<Config, Option> {                                        \
    static Option provide()                                                              \
      noexcept( std::is_nothrow_constructible<Option, decltype( ( Defaults ) )>::value ) \
    { return Option( Defaults ); }                                                       \
  }

    // This is an internal function used for extracting the arguments initializing the config type.
    // **It should not be specialized or overloaded.**
    template<typename Config, typename Option>
    constexpr auto provide_for()
#ifdef __cpp_variable_templates
      noexcept( noexcept( config::provider<Config, Option>() ) )
        -> decltype( config::provider<Config, Option>() )
    { return config::provider<Config, Option>(); }
#else
      noexcept( noexcept( config::Provider<Config, Option>::provide() ) )
        -> decltype( config::Provider<Config, Option>::provide() )
    { return config::Provider<Config, Option>::provide(); }
#endif
  } // namespace config
} // namespace pace

#endif
