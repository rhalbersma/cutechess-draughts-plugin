# CLAUDE.md

[CONTRIBUTING.md](CONTRIBUTING.md) is the authority on what a PR must pass, and
[`.clang-format`](.clang-format) on where the code sits on the page. This file is the authority on
how the code reads, which no gate checks. Code satisfies all three; nothing here licenses a
clang-format diff.

<!-- cpp-ci: begin comments -->
## Comments

What follows is about explanatory prose in hand-written C++. A license header, an `#endif` naming
its guard, the note saying what an `#include` was needed for, and a tool directive — `NOLINT`,
`IWYU pragma`, `GCOVR_EXCL_LINE`, `clang-format off` — are none of them prose, and none of them
bound by these rules. Other file types use their own comment syntax and are not covered at all.

- **One line each.** A comment is a single `//` line. Never continue it onto a second. A note that
  will not fit is carrying something that belongs in a name, a type, or a document; put it there
  rather than wrapping it across lines.
- **120 columns, indentation included.** This is a limit on a line that *is* a comment.
  `.clang-format` sets `ColumnLimit: 0` and will not wrap for you, so this is yours to hold. Code
  lines have no such limit and routinely run past it, and a comment trailing one inherits the room
  the code took: what is measured is the comment's own line, never the statement it annotates.
- **Self-contained.** Name no file in this repository, no issue or pull request, and no other
  comment — not design.md, not "as above", not "which X already records". A reader who has only the
  lines in front of them must be able to act on it. A standard clause, a paper number or another
  fixed outside citation is not a reference of that kind: it names the authority for a constraint
  the code cannot otherwise justify, and it stays valid wherever the line ends up.
- **Prefer a name.** Rename the variable, extract the function, or tighten the type before reaching
  for prose. The best comment is the one a good name made unnecessary.
- **Declarative, and about the code as it stands.** Say what the code does, not what it used to do
  or why it changed: no "used to", "no longer", "once answered", "now that X is gone". A reader
  cannot see the version you are contrasting with. History is in the commit logs.

Shorten to the claim the code cannot make for itself. A measurement, a standard citation or a
rejected alternative earns its line when it says why this code is the way it is; the reasoning that
led there belongs in a document or in the commit that made the change.
<!-- cpp-ci: end comments -->

## Include order

Three groups, in this order, with no blank line between them: this project's own headers, with those in quotes
first, then `<ludi/...>` and third-party ones such as `<boost/...>`, then the standard library.
Alphabetical by path within each group, so `<cstddef>` precedes `<functional>`.

`.clang-format` sets `SortIncludes: Never`, so nothing enforces this and nothing will reorder for
you. A file that already deviates is a file to fix, not the convention speaking.

A trailing `//` names what each include is for, and that comment, an `IWYU pragma` and a `NOLINT`
belong to the line rather than to the position: move the whole line or none of it. Reordering
changes which header is found first, so build and test afterwards rather than trusting that only
whitespace moved.

<!-- cpp-ci: begin trailing-return-types -->
## Trailing return types

Every function starts with `auto`. No leading return types, `main` included, which is
`auto main() -> int`. Constructors, destructors, conversion operators and deduction guides have no
return type of their own to write and are exempt.

Where the type is written it goes after the parameter list, never before it. Leaving it to
deduction is allowed, and is the better choice where the return statement states the type more
exactly than a written one would.

Where the arrow goes depends on what follows it.

**Same line**, for a declaration with no compound-statement body — `= default` and `= delete`
included — and for every lambda:

```cpp
[[nodiscard]] friend auto operator==(T const&, T const&) -> bool = default;
auto operator=(T const&) -> T& = delete;
for_each_block(n, len, [&](std::size_t pos, block_type mask) -> void { block_at(pos, ones, mask); });
```

**Indented new line**, in a function definition, where a body follows:

```cpp
[[nodiscard]] constexpr auto offset() const noexcept
        -> std::size_t
{
        return m_offset;
}
```
<!-- cpp-ci: end trailing-return-types -->

<!-- cpp-ci: begin one-order -->
## One order for a type's parts

A class's data members, its constructor's parameters and its accessors come in one order. A reader who has met one
meets the others in the same sequence, and the constructor's initializer list then follows its parameter list line
for line, in the declaration order `-Wreorder` already holds it to:

```cpp
class node
{
        State m_state;
        std::optional<Action> m_action;
        node const* m_parent = nullptr;
        // ...

public:
        constexpr node(State s, Action a, node const& parent);
        [[nodiscard]] constexpr auto state() const noexcept -> State const&;
        [[nodiscard]] constexpr auto action() const noexcept -> std::optional<Action> const&;
        [[nodiscard]] constexpr auto parent() const noexcept -> node const*;
};
```

A member that no parameter sets, as a ply counted from the parent, keeps its place among the members, and a parameter
with no member of its own, as a step cost added into a running total, comes after those that have one.
<!-- cpp-ci: end one-order -->

<!-- cpp-ci: begin language-already-says -->
## What the language already says

Do not write out what a declaration already has.

`constexpr` is not written on a **defaulted or deleted** member. The standard admits it there only
where the function would have been implicitly `constexpr` anyway, so it never carries information.

```cpp
[[nodiscard]] friend auto operator==(T const&, T const&) -> bool = default;
auto operator=(T const&) -> T& = delete;
```

`noexcept` is not written on a **defaulted** member either. Its exception specification is deduced from
what the definition calls, and a guarantee worth having is asserted in a test, which proves the deduced
answer rather than imposing one that a throwing member would turn into `std::terminate`.

```cpp
[[nodiscard]] T() = default;
static_assert(std::is_nothrow_default_constructible_v<T>);
```

The exception is a member over a dependency that throws nothing without declaring so, such as
`std::vector`'s `==` or `boost::container::static_vector`'s `swap`. There the deduced answer is wrong,
so the right one is written, and a comment names the dependency.

A **lambda** is implicitly `constexpr` when it is eligible, so that is not written either. It is also
not implicitly `noexcept`: `static_assert(!noexcept(plain(1)))` holds for a lambda with nothing
written on it. Write `noexcept` on a lambda where it is wanted, and keep it where it is already
there.
<!-- cpp-ci: end language-already-says -->

## What goes where

The extension knows the games and Cute Chess does not. The rules and the referee are in ludi-dctl: nothing
here decides whether a move is legal. Under `protocols/`, a bridge translates from one protocol to the next and is named
after both, as `hub_to_uci_bridge`. What speaks to an engine is in `engines.hpp`, so that `bridge.hpp` can be
tested without one. What only an operating system can do is in the examples of ludi-dctl, whose headers the bridges use.

## CI queue

The steward's queue of cpp-ci has nothing of this repository. Work goes to `main`, without a pull request, after
`tools/ci-local.sh` has passed in full. A push cancels the run of the package before it, so push once per round.

<!-- cpp-ci: begin nodiscard -->
## `[[nodiscard]]`

Every function that returns a value carries it. Two kinds do not.

**A reference handed back for chaining.** `operator@=` and anything else returning `*this` is meant to
be used or dropped as the caller pleases.

**A by-product the caller may reasonably ignore.** These return something worth having, and calling
them for their effect alone is ordinary use:

- `operator++(int)` and `operator--(int)`, whose old value `it++;` discards by design
- `insert`, `insert_range`, `emplace`, `emplace_hint` and `erase`, whose iterator or
  `pair<iterator, bool>` is a by-product of the modification
- `emplace_back` and the `unchecked_` and `try_` doors, whose reference or `optional<reference>` most
  callers never look at
- `test_set`, whose previous bit is useful and routinely dropped

A function returning `void` needs nothing: there is no result to discard.
<!-- cpp-ci: end nodiscard -->
