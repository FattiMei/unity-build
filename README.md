# Demo for a unity build
C/C++ projects are built from multiple translation units (TU) with the usual convention: one TU per file.
This allows for incremental and parallel builds.

Such builds have an inefficiency when multiple files include the same header.
The header file is processed for every file that includes it.
A **unity build** merges every file in a single translation unit via the `include` preprocessor directive.

```c
#include "src1.h"
#include "src2.h"
#include "src3.h"
```

## Tradeoffs of unity builds
  + better interprocedural optimization (e.g inlining)
  + faster build times
  + conceptually simpler
  - may use too much memory
  - all builds are full builds
  - needs care around name collisions and preprocessor defines

## Contents of this demo
I want to test this build technique on the lua codebase.
The code has not been designed for a unity build, so some edits are required.
In particular there are static function declarations with colliding names across source files.

My plan is to produce a tool based on [libClang](https://clang.llvm.org/docs/LibClang.html) that processes the source files and adapts them to a unity build.
In my particular case this would boil down to renaming static declarations, that is nevertheless a non-trivial task.

### Why simple string substitution doesn't work
Consider the following example

```c
static int foo() {
    // `foo` is a local variable
    int foo = 4;

    // `foo` is a member of a struct
    struct Bar bar;
    bar.foo = 2;

    return foo;
}
```

A string substitution will change the user comments, local variables and struct member accesses.
We need a *semantic* substitution

### Why macros complicate the analysis
Some variable or function references may be hidden behind macro expansions.
Consider this example

```c
#define CHECK(x) do { if (!check(x)) exit(1); } while (0);

static int check(int x);

int main(int argc, char* argv[]) {
    CHECK(argc);
}
```

the function `check` is referenced inside the `CHECK` macro expansion.
This makes it difficult to track where to apply the substitution.

