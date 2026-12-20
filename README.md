# RAII and the Design of the STL

*A two-day workshop in [Modern C++ Best Practices](https://www.uu.se/en/study/course?query=5SD818) at Uppsala University, Campus Gotland.*

What happens when an object that owns memory is copied, moved or destroyed? What does a type need to provide for the standard library's algorithms to work with it?

Across two sessions, students build a small integer-owning class, `NaiveVector`, using Test-Driven Development. They implement the ownership operations on the first day and extend the same type with the STL interface on the second.

## Workshop (2026 edition)

| Session | Material | Focus |
| --- | --- | --- |
| Day 1 | [Build an owning type with tests](day-1.md) | RAII, the Rule of Five, invariants, deep copying, exception safety and moving ownership. |
| Day 2 | [The Design of the STL](day-2.md) | Const-correct access, iterators, standard algorithms, value equality and regular types. |

The exercises begin with a new Google Test project in Visual Studio. Students develop the class one requirement at a time, checking its behaviour through tests and inspecting object lifetimes with the debugger. The Day 1 implementation carries directly into Day 2.

This deliberately small container lets us explore the mechanics of ownership and generic algorithms. The Rule of Zero and standard containers are the usual starting point for application code.

## Further example after the workshop

The [reference implementation](main.cpp) shows how the container idea can be extended to a generic `Vec<T>`. It uses `std::unique_ptr<T[]>` to manage the array, adds range and initializer-list constructors, and demonstrates comparison, swapping and standard-library algorithms. It is an educational example of the optional extensions.

The workshop's required integer class uses an explicit array owner, a read-only `data()` observer and free comparison functions. The generic example explores a different implementation and additional interface choices.

To run the example, open [RAII_Reference.sln](RAII_Reference.sln) in Visual Studio 2026 with **Desktop development with C++** installed. Select **Debug | x64** to run the example's assertion checks.

The previous edition is retained under the `2025` tag.
