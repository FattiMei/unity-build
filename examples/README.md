# Examples of failure modes when making a unity build

## One definition rule violations

```c
#file a.c
static int check(int x);

#file b.c
static int check(int x);
```

Two top scope declarations have the same name, the compiler throws an error.
We can reliably identify those instances with libclang.


## Macros that get expanded outside the desired region

```c
#file a.c
#define has_error 1

#file b.c
int validate(..) {
    int has_error = 0;

    ...

    return has_error;
}
```

It's difficult to find all the places that a macro could be expanded in other files.
It's better to just `#undef` all macro definitions at the end of each file


## Function overloads (C++)

```c++
#include <iostream>


#ifdef UNITY_BUILD

// this overload would come from a different translation unit
bool is_double(float x) {
	return false;
}

#endif // UNITY_BUILD


bool is_double(double x) {
	return true;
}


int main(void) {
	float x;

	if (is_double(x)) {
		std::cout << "A float is a double" << std::endl;
	} else {
		std::cout << "A float is NOT a double" << std::endl;
	}

	return 0;
}
```

This is an instance where implicit casts and function overloading bites back.

