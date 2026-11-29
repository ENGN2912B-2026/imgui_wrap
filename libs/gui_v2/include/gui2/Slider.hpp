//  Copyright (c) 2026 Daniel Moreno. All rights reserved.
//
#pragma once

#include <gui2/Widget.hpp>
#include <gui2/Identifier.hpp>
#include <gui2/Actions.hpp>

#include <concepts>
#include <functional>
#include <source_location>
#include <stdexcept>
#include <string>
#include <utility>

namespace gui2
{
  template<typename T>
  concept SliderValue =
    std::same_as<T, int> ||
    std::same_as<T, float> ||
    std::same_as<T, double>;

  //! \brief A Slider lets the user choose a value within a numeric range.
  template<typename T>
  class Slider
  {
    static_assert(SliderValue<T>,
      "Slider supports int, float, and double values");

  public:
    //! \brief Constructs a Slider with the given identifier and value.
    //! \param[in] id The identifier of the Slider. It must be unique within
    //!               the application.
    //! \param[in] value A pointer to the value edited by the Slider. The
    //!                  Slider does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] min The minimum value of the Slider.
    //! \param[in] max The maximum value of the Slider.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \throw std::invalid_argument if value is nullptr.
    template<Identifier Id>
    Slider(Id&& id,
           T* value,
           T min,
           T max,
           std::function<void()> onEditFinished = {});

    //! \brief Constructs a formatted Slider with the given identifier and
    //!        value.
    //! \param[in] id The identifier of the Slider. It must be unique within
    //!               the application.
    //! \param[in] value A pointer to the value edited by the Slider. The
    //!                  Slider does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] min The minimum value of the Slider.
    //! \param[in] max The maximum value of the Slider.
    //! \param[in] format The format string used to display the value.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \throw std::invalid_argument if value is nullptr.
    template<Identifier Id>
    Slider(Id&& id,
           T* value,
           T min,
           T max,
           std::string format,
           std::function<void()> onEditFinished = {});

    //! \brief Constructs a Slider with an identifier generated from its
    //!        source location and a pointer to the value it edits.
    //! \param[in] value A pointer to the value edited by the Slider. The
    //!                  Slider does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] min The minimum value of the Slider.
    //! \param[in] max The maximum value of the Slider.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \param[in] location The source location where the Slider is constructed.
    //! \throw std::invalid_argument if value is nullptr.
    Slider(T* value,
           T min,
           T max,
           std::function<void()> onEditFinished = {},
           std::source_location location = std::source_location::current());

    //! \brief Constructs a formatted Slider with an identifier generated from
    //!        its source location and a pointer to the value it edits.
    //! \param[in] value A pointer to the value edited by the Slider. The
    //!                  Slider does not take ownership of the value, and the
    //!                  caller must ensure it remains valid while the widget
    //!                  is used.
    //! \param[in] min The minimum value of the Slider.
    //! \param[in] max The maximum value of the Slider.
    //! \param[in] format The format string used to display the value.
    //! \param[in] onEditFinished The callback to invoke when the user finishes
    //!                           editing the value. It is called only if the
    //!                           value has changed.
    //! \param[in] location The source location where the Slider is constructed.
    //! \throw std::invalid_argument if value is nullptr.
    Slider(T* value,
           T min,
           T max,
           std::string format,
           std::function<void()> onEditFinished = {},
           std::source_location location = std::source_location::current());

    //! \brief Returns the identifier of the Slider.
    const std::string& getId() const { return id_; }

    //! \brief Returns the name of the Slider.
    //!
    //! If the identifier type used at construction time provides a name, this
    //! function returns that name. Otherwise, it returns an empty string.
    const std::string& getName() const { return name_; }

    //! \brief Returns a pointer to the value edited by the Slider.
    T* getValuePtr() { return value_; }

    //! \brief Returns a pointer to the value edited by the Slider.
    const T* getValuePtr() const { return value_; }

    //! \brief Returns the minimum value of the Slider.
    T getMin() const { return min_; }

    //! \brief Returns the maximum value of the Slider.
    T getMax() const { return max_; }

    //! \brief Returns the format string used to display the value.
    const std::string& getFormat() const { return format_; }

    //! \brief Executes the edit-finished callback if it is set.
    void onEditFinished() const
    {
      if (onEditFinished_) { onEditFinished_(); }
    }

    //! \brief Adds an action to be executed during the next display cycle.
    //! \param[in] action The action to add.
    void addAction(Actions action) { actions_ |= action; }

    //! \brief Takes and clears all existing actions.
    //! \return The actions that were taken.
    Actions takeActions() { return std::exchange(actions_, Actions::None); }

  private:
    std::string id_;
    std::string name_;
    T* value_;
    T min_;
    T max_;
    std::function<void()> onEditFinished_;
    std::string format_;
    Actions actions_ = Actions::None;
  };

  // Type aliases for common Slider configurations
  using IntSlider = Slider<int>;
  using FloatSlider = Slider<float>;
  using DoubleSlider = Slider<double>;

} // namespace gui2

namespace gui2
{
  template<typename T>
  template<Identifier Id>
  Slider<T>::Slider(Id&& id,
                    T* value,
                    T min,
                    T max,
                    std::function<void()> onEditFinished)
    : Slider<T>{std::forward<Id>(id), value, min, max, std::string{},
                std::move(onEditFinished)}
  {
  }

  template<typename T>
  template<Identifier Id>
  Slider<T>::Slider(Id&& id,
                    T* value,
                    T min,
                    T max,
                    std::string format,
                    std::function<void()> onEditFinished)
    : id_{id.getValueStr()}
    , value_{value}
    , min_{min}
    , max_{max}
    , onEditFinished_{std::move(onEditFinished)}
    , format_{std::move(format)}
  {
    if (value == nullptr)
    {
      throw std::invalid_argument{"Slider value pointer cannot be nullptr"};
    }

    if constexpr (IdentifierWithName<std::remove_cvref_t<Id>>)
    {
      name_ = id.getName();
    }
  }

  template<typename T>
  inline Slider<T>::Slider(
    T* value,
    T min,
    T max,
    std::function<void()> onEditFinished,
    std::source_location location)
    : Slider<T>{value, min, max, std::string{}, std::move(onEditFinished),
                std::move(location)}
  {
  }

  template<typename T>
  inline Slider<T>::Slider(
    T* value,
    T min,
    T max,
    std::string format,
    std::function<void()> onEditFinished,
    std::source_location location)
    : value_{value}
    , min_{min}
    , max_{max}
    , onEditFinished_{std::move(onEditFinished)}
    , format_{std::move(format)}
  {
    if (value == nullptr)
    {
      throw std::invalid_argument{"Slider value pointer cannot be nullptr"};
    }

    LocationId id{std::move(location)};
    id_ = id.getValueStr();
  }
}
