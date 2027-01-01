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
