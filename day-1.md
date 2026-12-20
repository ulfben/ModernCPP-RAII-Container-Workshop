# Day 1: Build an owning type with tests

What actually happens when you copy, move or destroy an object that owns memory? Today you will find out by building `NaiveVector`, a small class that owns an array of integers. Write tests as you go, and use the debugger to follow what happens to the memory.

The goal is to understand the **big five** and why a resource-owning class needs them. Most classes should let members such as [`std::vector`](https://en.cppreference.com/cpp/container/vector) or [`std::string`](https://en.cppreference.com/cpp/string/basic_string) handle ownership instead. Then you can follow the **Rule of Zero** and let those members do this work for you. Today we are looking under the hood.

## AI: aim for 0

Aim for **[AI:0](https://0rwx.com/)** in the [0rwx framework](https://0rwx.com/): work through the exercise yourself. **[AI:r](https://0rwx.com/) guidance is fine when needed** to find your way around the standard library, understand C++ syntax, investigate a bug, or suggest additional test cases in plain language.

**Write every test and every line of implementation yourself.** Ask for hints and explanations without code, and do not accept AI code completions. Retyping an AI-generated solution does not make the design your own.

The goal is to build muscle memory for setting up test projects and writing tests, and to discover designs through TDD.

## The two sessions

| Session | Focus | What you will have afterwards |
| --- | --- | --- |
| Day 1 | RAII and the Rule of Five | An array you can construct, copy, move and test |
| [Day 2](day-2.md) | The design of the STL | Extend the same integer class with iterators and standard algorithms |

## Work one requirement at a time

### The TDD cycle

1. **Red:** write one small failing test. Stop as soon as it fails; a compilation failure counts too.
2. **Green:** write only enough implementation code to make that test pass.
3. **Refactor:** improve the tests and implementation without changing their behaviour. Keep all tests passing, then repeat.

<details>
<summary>Reminder: Google Test in Visual Studio</summary>

1. In your solution, choose **Add > New Project**, select **C++**, and choose **Google Test Project**. If the template is missing, install the Google Test component with the **Desktop development with C++** workload.
2. Keep the generated `pch.h` and `pch.cpp`. The template includes `gtest/gtest.h` through `pch.h`, so keep `#include "pch.h"` first in your test file.
3. Replace the sample test with your first test for this exercise. Add the standard-library headers you need.
4. Build the solution, open **Test > Test Explorer**, and run the tests after each small change. The project supplies the test runner; you do not need to write a `main()`.
5. Add a new header file, `NaiveVector.hpp`, to the project and define `class NaiveVector {};` inside the `workshop` namespace. Step 1 below shows how.

**Without precompiled headers:** include `gtest/gtest.h` directly. Do not remove `pch.h` while precompiled headers are still enabled.

</details>

<details>
<summary>Reminder: pair programming</summary>

**At the keyboard:** keep Visual Studio open, write the tests and code, and run the tests.

**With the instructions:** keep this page open, read the next requirement aloud, discuss what to test next, and help interpret the result.

**Swap roles regularly** so both of you get time at the keyboard. For example, swap after a test passes.

</details>

Use one test for one behaviour. The suggestions below are starting points for tests you write yourselves. Choose small values, predict the result together, run the test, and explain what it tells you. Commit after each checkpoint.

## 0. Set up the project

Create a **C++ Google Test Project** in Visual Studio. It already contains `test.cpp`: keep that file for your tests, and keep `#include "pch.h"` first if precompiled headers are enabled. The project supplies the test runner, so you do not need your own `main()`.

Build and run the generated sample test in **Test Explorer** to check that the project works.

| Setting | Value |
| --- | --- |
| C++ language standard | Latest, as in the course exercises |
| Warning level | Level 4 (`/W4`) |
| Treat warnings as errors | Enabled for your code |
| Code analysis on build | Enabled |
| Analysis rules | Microsoft Recommended Native Rules or C++ Core Check Rules |

We only care about warnings in our own code. Google Test **will** generate several warnings, especially from the static analyzer. We should suppress those so that warnings from our own code do not disappear in the noise.

<details>
<summary>Silencing Google Test warnings</summary>

Google Test's own headers can generate compiler and static-analysis warnings. In Visual Studio with MSVC, replace the existing Google Test include in `pch.h` with this block. Keep just one `#pragma once` at the top of the file:

```cpp
#pragma once
#include <CodeAnalysis/Warnings.h>

#pragma warning(push, 0)
#pragma warning(disable : ALL_CODE_ANALYSIS_WARNINGS)
#include <gtest/gtest.h>
#pragma warning(pop)
```

- `warning(push, 0)` saves your warning settings and lowers compiler warnings while reading the included headers.
- `ALL_CODE_ANALYSIS_WARNINGS` comes from Microsoft's `CodeAnalysis/Warnings.h` and also suppresses its static-analysis warnings there.
- `warning(pop)` restores your settings for the code that follows.

**Keep `NaiveVector.hpp` and your other headers outside this block.** In `test.cpp`, keep `#include "pch.h"` first. Use **Build > Rebuild Solution** after editing the precompiled header.

**If warnings still appear at `TEST` or assertions in `test.cpp`:** Google Test uses macros that expand into more C++ code in your test file. The include wrapper above does not cover that generated code.

First check that the warning comes from the framework expansion. If it does, add these helpers to `pch.h`, after the `#pragma warning(pop)` above:

```cpp
#define DISABLE_WARNINGS_FROM_GTEST \
    __pragma(warning(push)) \
    __pragma(warning(disable : 26446 26455 26426 26409 26477 26433 26818 26440))

#define RESTORE_WARNINGS __pragma(warning(pop))
```

These MSVC-specific helpers package the same save, disable and restore operations for reuse. The warning numbers cover checks that Google Test's generated code can trigger. You can copy this setup helper without needing to learn how to write macros for this workshop.

In `test.cpp`, wrap an existing affected test like this. Keep all your includes above the wrapper:

```cpp
DISABLE_WARNINGS_FROM_GTEST

TEST(NaiveVector, StartsEmpty) {
    const workshop::NaiveVector values;
    EXPECT_TRUE(values.empty());
}

RESTORE_WARNINGS
```

Use the wrapper around the test you already have; you do not need to add a second test with the same name. Rebuild after changing `pch.h`, and check the remaining diagnostics.

**The scope matters:** the selected warning numbers are disabled for everything between these two macros, including your own statements in the test body. The helper cannot tell which code was written by Google. Other warning numbers stay enabled, and `RESTORE_WARNINGS` restores the previous settings afterwards. Keep `NaiveVector.hpp` outside the wrapper and keep analysing your class normally.

Use this helper only when framework warnings remain. For a justified exception in your own implementation, use the single-line suppression explained alongside `at()` instead.

The numbers you see can vary with your Google Test version, toolset and active rules. Read each diagnostic before extending the list. This helper follows the approach in [Ulf's original Google Test warning gist](https://gist.github.com/ulfben/9cc03b6522db82322d1c4f8b13753554).

References: [MSVC warning pragmas](https://learn.microsoft.com/en-us/cpp/preprocessor/warning) and [C++ Core Guidelines checks](https://learn.microsoft.com/en-us/cpp/code-quality/using-the-cpp-core-guidelines-checkers).

</details>

Create a local Git repository and make a starting commit.

## 1. Add your class

In **Solution Explorer**, right-click your project and choose **Add > New Item**. Select **Header File**, name it **NaiveVector.hpp**, and add this starting point:

```cpp
#pragma once

namespace workshop {
class NaiveVector {
public:
};
}
```

In `test.cpp`, add `#include "NaiveVector.hpp"` after `pch.h`. You can use `using workshop::NaiveVector;` in this test file to avoid writing the namespace before every use.

Write the class's member functions inside its definition in `NaiveVector.hpp`. Add any standard-library headers it needs there too. Keep using this header throughout the workshop; you do not need a separate implementation file.

## 2. Find and declare the big five

Look up the declarations of these five special member functions and add them under `public:`, each with `= delete`:

- [Destructor](https://en.cppreference.com/w/cpp/language/destructor.html).
- [Copy constructor](https://en.cppreference.com/w/cpp/language/copy_constructor.html).
- [Copy-assignment operator](https://en.cppreference.com/w/cpp/language/as_operator.html).
- [Move constructor](https://en.cppreference.com/w/cpp/language/move_constructor.html).
- [Move-assignment operator](https://en.cppreference.com/w/cpp/language/move_assignment.html).

Use the slides, the book or these references. **You are not expected to know the declarations by heart.** Notice the return types and the difference between `&` and `&&`. Use `noexcept` on the two move operations.

`= delete` means “this operation is not available.” We will replace these declarations with implementations one at a time. Deleting the destructor also prevents us from creating an ordinary local object; we will enable it in the next step.

## 3. Write the first test

Replace the sample test in `test.cpp` with this:

```cpp
#include "pch.h"
#include "NaiveVector.hpp"
#include <cstddef>

using workshop::NaiveVector;

TEST(NaiveVector, StartsEmpty) {
    const NaiveVector values;

    EXPECT_EQ(std::size_t{0}, values.size());
    EXPECT_TRUE(values.empty());
    EXPECT_EQ(nullptr, values.data());
}
```

Try to build it. What is missing? A compilation failure is our first red test.

Add a default constructor with an empty body: `NaiveVector() noexcept {}`. Replace the deleted [destructor](https://en.cppreference.com/w/cpp/language/destructor.html) with an empty body too; there is no memory to release yet. Keep the four copy and move operations deleted until you reach their steps.

Add these observers and make the test pass:

```cpp
std::size_t size() const noexcept;
bool empty() const noexcept;
const int* data() const noexcept;
```

Use two private members: [`std::size_t size_`](https://en.cppreference.com/cpp/types/size_t) and `int* data_`. Include [`<cstddef>`](https://en.cppreference.com/cpp/header/cstddef) in your header. Now give the default constructor its first job: initialise `size_` to `0` and `data_` to `nullptr`. Do this before running the test, so it can safely check the empty state.

`data()` gives us a way to check the storage in our tests. It returns the pointer to NaiveVector's internal memory, or `nullptr` when empty. The caller can read through it, but does not own the memory and must not delete it.

## 4. Give the object some values

Add this constructor:

```cpp
explicit NaiveVector(std::size_t count, int value = 0);
```

`NaiveVector(3, 7)` owns three integers, all initially `7`. Omitting the second argument initialises them to zero. A count of zero produces the same empty state as default construction.

To give every element its starting value, use [std::fill_n](https://en.cppreference.com/w/cpp/algorithm/fill_n.html) from [`<algorithm>`](https://en.cppreference.com/cpp/header/algorithm). It works with a pointer and a count, so your class does not need `begin()` or `end()` yet.

Include [`<algorithm>`](https://en.cppreference.com/cpp/header/algorithm) in `NaiveVector.hpp`. In this constructor, initialise `size_` with `count` and `data_` with `nullptr`, then allocate and fill the array in the constructor body:

```cpp
if (!empty()) {
    data_ = new int[size()];
    std::fill_n(data_, size(), value);
}
```

Read the call as “starting at `data_`, fill `size_` elements with `value`.” `fill_n` writes into memory you have already allocated; it does not allocate the array for you. When the count is zero, the pointer stays null.

Now the class allocates memory, its [destructor](https://en.cppreference.com/w/cpp/language/destructor.html) must release it. Since we used `new[]` the destructor must call `delete[]`.

Add checked access so tests can read and change values:

```cpp
int& at(std::size_t index);
const int& at(std::size_t index) const;
```

Both overloads throw [`std::out_of_range`](https://en.cppreference.com/cpp/error/out_of_range) when `index >= size()`. Include [`<stdexcept>`](https://en.cppreference.com/cpp/header/stdexcept) in the header. These functions are not `noexcept`.

<details>
<summary>Silencing one warning in your own code</summary>

Your `at()` implementation may trigger a warning about pointer arithmetic or unchecked indexing. Static analysis is useful, but it is not an oracle. It flags patterns that attract bugs: places where it is easy to make a mistake. A warning is a reason to investigate, not proof that the code is wrong.

In most application code, use a container or another safe interface instead of indexing through a raw pointer. Here we are writing that interface ourselves, so we need a small amount of low-level access.

We can justify the access in `at()` when both of these are true:

- The bounds check throws before access whenever `index >= size_`.
- Our class invariant guarantees that `data_` points to an array of `size_` live integers whenever the object is nonempty. Every constructor, copy and move must preserve that promise.

If those conditions hold, the remaining index is valid. The analyser may still flag the raw-pointer operation. In MSVC, you can document the reason and suppress that specific warning for the next line only. For example, inside `at()`:

```cpp
if (index >= size_) {
    throw std::out_of_range("NaiveVector::at");
}

// Index checked above; data_ owns size_ live integers.
#pragma warning(suppress : 26481)
return data_[index];
```

`warning(suppress : 26481)` suppresses [C26481: pointer arithmetic](https://learn.microsoft.com/en-us/cpp/code-quality/c26481) on the following line. Array indexing through an `int*` uses pointer arithmetic too. The suppression ends automatically; the rest of your code keeps its warnings.

**Use the number from your actual diagnostic.** If you get [C26446: unchecked subscript](https://learn.microsoft.com/en-us/cpp/code-quality/c26446), investigate it and use `26446` for that warning instead. The number you see depends on the code, toolset and enabled rules. Apply the same reasoning to the const overload.

Keep the reason beside the suppression. It records a decision you have checked; it does not make an unsafe operation safe. Keep the bounds tests, and revisit this reasoning if you change how the class stores or owns its elements.

See [MSVC's warning pragma reference](https://learn.microsoft.com/en-us/cpp/preprocessor/warning) for `suppress`, `push` and `pop`.

</details>

**Test first, in small steps:**

- Check the size and initial values, including the last element.
- Check that `data()` is non-null and points to the first element: compare it with `&values.at(0)`.
- Change an element through `at()` and check that its neighbours stay unchanged.
- Read elements through a const object.
- Test a count of zero, access to an empty object, and access at exactly `size()`. Use `EXPECT_THROW` for invalid access.

Step into construction and destruction in the debugger. A test can check the values and addresses; it does not show that the array was freed correctly.

## 5. Copy without sharing storage

Replace the deleted [copy constructor](https://en.cppreference.com/w/cpp/language/copy_constructor.html) with an implementation:

```cpp
NaiveVector(const NaiveVector& other);
```

The copy should have the same size and values, but **its own array**.

**Test first:** copy a nonempty object. Check equal values and different `data()` pointers with `EXPECT_NE`. Then change an element in the copy and check that the original is unchanged. Try changing the original too.

Also copy an empty object: both objects should be empty with null pointers. Distinct storage is only meaningful when there are elements to store.

Add a lifetime test: create a copy in an inner scope, let it be destroyed, then check that the original is still usable.

**Discuss:** Why would a compiler-generated copy of `data_` be a problem? Why is checking equal values alone not enough?

## 6. Replace a value by copying

Replace the deleted [copy-assignment operator](https://en.cppreference.com/w/cpp/language/as_operator.html) with an implementation:

```cpp
NaiveVector& operator=(const NaiveVector& other);
```

The destination already exists and may already own an array. Replace its contents with an independent copy of the source, release its old array, and return a reference to the destination.

**Test first:**

- Assign a three-element source into a destination with a different-sized array. Check the resulting size, values, distinct `data()` pointers and independent changes.
- Assign an empty object into a nonempty one, and a nonempty object into an empty one.
- Assign an object to itself. Its size and values should stay unchanged.

What if allocating the new array fails? Leave the destination unchanged and do not leak memory. This is the [strong exception guarantee](https://en.cppreference.com/w/cpp/language/exceptions.html#Exception_safety): the operation either succeeds or leaves things as they were.

Work out the order of operations together. Which step can throw? When is it safe to release the old array? Explain this path by reading the code; you do not need to force an allocation failure in your tests.

## 7. Transfer ownership by moving

Implement the [move constructor](https://en.cppreference.com/w/cpp/language/move_constructor.html) and [move-assignment operator](https://en.cppreference.com/w/cpp/language/move_assignment.html), replacing their deleted declarations:

```cpp
NaiveVector(NaiveVector&& other) noexcept;
NaiveVector& operator=(NaiveVector&& other) noexcept;
```

A move should transfer the existing array instead of allocating and copying its elements. For our class, moving between two different objects leaves the source empty and ready to use again. That is a choice we make for `NaiveVector`; other types can make different promises.

Include [`<utility>`](https://en.cppreference.com/cpp/header/utility) in `test.cpp` for [`std::move`](https://en.cppreference.com/cpp/utility/move). Test construction and assignment separately.

**Test first:**

- Before moving, save the nonempty source's `data()` pointer. After move construction, check that the destination has that exact pointer and the expected values. Check that the source has size zero and a null pointer.
- Move-assign into a destination that already owns an array. Again check the transferred pointer, values and empty source.
- Move from an empty object.
- Reuse a moved-from object by assigning a newly constructed value to it.
- Try self-move. The object must remain safe to destroy and usable after assigning a fresh value. You do not need to preserve its old values in this case.

Use the debugger to follow what happens to the destination's old array during [move assignment](https://en.cppreference.com/w/cpp/language/move_assignment.html). The pointer checks show the transfer; they do not show that old memory was released.

**Discuss:** Does [`std::move`](https://en.cppreference.com/cpp/utility/move) itself move the array? Which member function does that work? Why can our move operations be `noexcept`?

## 8. Check and explain your work

Run the full suite. Check the lifetimes of empty objects, copies, moved-from objects and objects whose old arrays were replaced.

Both partners should be able to explain:

- How do your tests distinguish copying from moving?
- What happens if allocation fails during copying?
- What did you check in the debugger that your tests do not tell you?

Commit the working class and tests. Keep them for the next session, when you will add the STL interface to your integer class. Making it a template is an optional extension.

## Remember the Rule of Zero

Look at how much work we did just to own an array correctly. If our class had a [`std::vector<int>`](https://en.cppreference.com/cpp/container/vector) member instead, that member would handle the memory, copying, moving and cleanup for us. We would not need to write any of the big five ourselves. That is the [Rule of Zero](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-zero), and it should be your usual starting point when designing a class.

Keep your `NaiveVector` as it is for the next session. Today we wrote the ownership machinery so we could understand how it works.

## Reading and references

- *A Tour of C++*, third edition: **6.2 Copy and Move; 6.3 Resource Management**. Use **5.2 Concrete Types** as a refresher.
- [C++ Core Guidelines: default operations](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-ctor), especially [C.20: Rule of Zero](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-zero) and [C.21: Rule of Five](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#Rc-five).
- [GoogleTest primer](https://google.github.io/googletest/primer.html) and [assertion reference](https://google.github.io/googletest/reference/assertions.html).
- [Google Test in Visual Studio](https://learn.microsoft.com/en-us/visualstudio/test/how-to-use-google-test-for-cpp?view=visualstudio).

<details>
<summary>Optional bonus: try AddressSanitizer</summary>

Feel free to try running your tests with [MSVC AddressSanitizer](https://learn.microsoft.com/en-us/cpp/sanitizers/asan?view=msvc-170). Follow Microsoft's setup instructions if you want to experiment. It can help find problems such as double deletion, use-after-free and access outside an allocation.

Google Test and the toolchain setup can complicate the results, so treat this as an optional experiment. If it gets in the way, leave it for another time and continue with your normal test setup.

Investigate any reports before drawing conclusions. A clean run does not prove that the class is correct or that it has no memory leaks.

</details>
